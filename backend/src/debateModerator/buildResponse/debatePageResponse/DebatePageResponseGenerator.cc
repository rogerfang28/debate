#include "DebatePageResponseGenerator.h"
#include "../../../utils/pathUtils.h"
#include "debate.pb.h"
#include "../../../utils/Log.h"
#include <iostream>
#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <vector>
#include "./BuildCollection.h"
#include "../../event-handlers/DuelHandler/DuelHandler.h"
#include "../../../utils/DebateLock.h"
#include <ctime>

void DebatePageResponseGenerator::BuildDebatePageResponse(
    moderator_to_vr::ModeratorToVRMessage& responseMessage,
    const int& user_id,
    const user::User& userProto,
    DebateWrapper& debateWrapper
) {
    user_engagement::DebatingInfo debatingInfo = userProto.engagement().debating_info();
    Log::info("[DebatePageResponseGenerator] Building debate page response for user: " + std::to_string(user_id));
    // based on the current claim id, generate the children claims and sentences and parent claim
    int currentClaimId = debatingInfo.current_claim().id();
    debate::Claim currentClaim = debateWrapper.getClaimById(currentClaimId);
    debatingInfo.mutable_current_claim()->set_sentence(currentClaim.sentence());
    debatingInfo.mutable_current_claim()->set_id(currentClaim.id()); // already there
    debatingInfo.mutable_current_claim()->set_creator_id(currentClaim.creator_id());

    debate::Claim parentClaim = debateWrapper.findClaimParent(currentClaimId);
    debatingInfo.mutable_parent_claim()->set_sentence(parentClaim.sentence());
    debatingInfo.set_current_claim_description(currentClaim.description());
    debatingInfo.mutable_parent_claim()->set_id(parentClaim.id());
    debatingInfo.mutable_parent_claim()->set_creator_id(parentClaim.creator_id());

    // A 1v1 match leaves out what this reader may not see yet (utils/Duel.h).
    CollectionFilter matchFilter;
    const bool inMatch = DuelHandler::FilterFor(debatingInfo.debate_id(), user_id,
                                                static_cast<int64_t>(std::time(nullptr)), debateWrapper, &matchFilter);
    const CollectionFilter* filter = inMatch ? &matchFilter : nullptr;

    // find  the links under current claim proof
    std::vector<int> link_ids = debateWrapper.findLinksUnder(currentClaimId);
    for (int link_id : link_ids) {
        Log::debug("[DebatePageResponseGenerator] Processing link ID: " + std::to_string(link_id));
        debate::Relationship::Link link = debateWrapper.getLinkById(link_id).link();
        if (filter != nullptr &&
            (filter->hiddenClaims.count(link.connect_from()) || filter->hiddenClaims.count(link.connect_to()))) {
            continue;
        }
        user_engagement::LinkInfo* linkInfo = debatingInfo.add_links();
        linkInfo->set_id(link_id);
        linkInfo->set_connect_from(link.connect_from());
        linkInfo->set_connect_to(link.connect_to());
        linkInfo->set_connection(link.connection());
        linkInfo->set_creator_id(link.creator_id());
        Log::debug("[DebatePageResponseGenerator] Found link from " + std::to_string(link.connect_from())
            + " to " + std::to_string(link.connect_to())
            + " with connection: " + link.connection());
    }
    // set the statement collection
    debate::Collection* collection = responseMessage.mutable_collection();
    // find all the users in the debate
    std::vector<int> user_ids = debateWrapper.findUsersInDebate(debatingInfo.debate_id());
    debate::CollectionSpecification collectionSpec = userProto.collection_spec();
    *collection = BuildCollection::BuildForDebateAndUsers(collectionSpec.debate_id(), user_ids, debateWrapper,
                                                          inMatch ? &matchFilter : nullptr);
    // user_ids for now is still all users

    // The debate's own name, when it differs from its main claim.
    debatingInfo.clear_debate_name();
    {
        const std::vector<uint8_t> bytes = debateWrapper.getDebateProtobuf(collectionSpec.debate_id());
        debate::Debate d;
        if (!bytes.empty() && d.ParseFromArray(bytes.data(), static_cast<int>(bytes.size())) && !d.topic().empty()) {
            const debate::Claim root = debateWrapper.getClaimById(d.root_claim_id());
            if (root.id() == d.root_claim_id() && root.sentence() != d.topic()) debatingInfo.set_debate_name(d.topic());
        }
    }

    *responseMessage.mutable_user()->mutable_engagement()->mutable_debating_info() = debatingInfo;

    // What the viewer holds by their own act, replayed from the move log in
    // order: an ASSERT (a claim or challenge they made) or an ACCEPT adds it,
    // an UNACCEPT, CONCEDE or RETRACT takes it away. Only for the claim
    // panel's explanation; statuses themselves come from the status engine.
    std::vector<debate::Move> moves = BuildCollection::MovesFor(collectionSpec.debate_id(), debateWrapper, filter);
    std::sort(moves.begin(), moves.end(),
              [](const debate::Move& a, const debate::Move& b) { return a.seq() < b.seq(); });
    std::set<int> held;
    const int viewer = userProto.user_id();
    for (const debate::Move& m : moves) {
        if (m.actor_id() != viewer) continue;
        const bool onClaim = m.target_type() == debate::TARGET_CLAIM;
        switch (m.type()) {
            case debate::ASSERT:
                if (onClaim) held.insert(m.target_id());
                for (int id : m.created_claim_ids()) held.insert(id);
                break;
            case debate::OPPOSE:
                for (int id : m.created_claim_ids()) held.insert(id);
                break;
            case debate::ACCEPT:
                if (onClaim) held.insert(m.target_id());
                break;
            case debate::UNACCEPT:
            case debate::REJECT:
            case debate::CONCEDE:
            case debate::RETRACT:
                if (onClaim) held.erase(m.target_id());
                break;
            default:
                break;
        }
    }
    auto* out = responseMessage.mutable_user()->mutable_engagement()->mutable_debating_info();
    out->clear_viewer_held_claim_ids();
    for (int id : held) out->add_viewer_held_claim_ids(id);
    // The viewer's own claims they can no longer delete: someone else has
    // answered them or taken a position on them.
    out->clear_viewer_locked_claim_ids();
    for (const auto& entry : collection->claims_by_id()) {
        if (viewer <= 0 || entry.second.creator_id() != viewer) continue;
        if (debate_lock::OthersTouchedClaim(*collection, moves, entry.first, viewer)) {
            out->add_viewer_locked_claim_ids(entry.first);
        }
    }

    // Readers' votes: each person's latest own mark on a claim, in log order.
    // ACCEPT is agree, REJECT is disagree, UNACCEPT clears either. Claims
    // someone made or challenged aren't votes: only these explicit marks are.
    std::map<std::pair<int, int>, int> mark;  // (claim, actor) -> +1 / -1
    for (const debate::Move& m : moves) {
        if (m.target_type() != debate::TARGET_CLAIM) continue;
        const std::pair<int, int> key{m.target_id(), m.actor_id()};
        if (m.type() == debate::ACCEPT) mark[key] = 1;
        else if (m.type() == debate::REJECT) mark[key] = -1;
        else if (m.type() == debate::UNACCEPT) mark.erase(key);
    }
    std::map<int, std::pair<int, int>> votes;  // claim -> (agree, disagree)
    out->clear_viewer_rejected_claim_ids();
    for (const auto& [key, value] : mark) {
        auto& v = votes[key.first];
        (value > 0 ? v.first : v.second)++;
        if (value < 0 && key.second == viewer) out->add_viewer_rejected_claim_ids(key.first);
    }
    out->clear_vote_claim_ids();
    out->clear_vote_agree();
    out->clear_vote_disagree();
    for (const auto& [claimId, v] : votes) {
        out->add_vote_claim_ids(claimId);
        out->add_vote_agree(v.first);
        out->add_vote_disagree(v.second);
    }

    // Every concession, anyone's: a public move, shown to every reader. The
    // payload names the challenge given way to, and the concession box if
    // the conceder said anything.
    out->clear_conceded_relation_ids();
    out->clear_conceder_ids();
    out->clear_concession_claim_ids();
    auto numberAfter = [](const std::string& payload, const std::string& key) {
        const std::string needle = "\"" + key + "\":";
        const size_t at = payload.find(needle);
        int value = 0;
        for (size_t i = at == std::string::npos ? payload.size() : at + needle.size();
             i < payload.size() && std::isdigit(static_cast<unsigned char>(payload[i])); ++i) {
            value = value * 10 + (payload[i] - '0');
        }
        return value;
    };
    for (const debate::Move& m : moves) {
        if (m.type() != debate::CONCEDE) continue;
        const int relationId = numberAfter(m.payload(), "challenge_relation_id");
        if (relationId <= 0) continue;
        out->add_conceded_relation_ids(relationId);
        out->add_conceder_ids(m.actor_id());
        out->add_concession_claim_ids(numberAfter(m.payload(), "concession_claim_id"));
    }
}
