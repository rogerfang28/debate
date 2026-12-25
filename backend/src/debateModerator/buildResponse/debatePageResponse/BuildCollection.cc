#include "BuildCollection.h"
#include "../../../utils/Log.h"
#include "../../../statusEngine/StatusEngine.h"
#include "../../../utils/RelationBuilder.h"
#include "../../../utils/Ordered.h"
#include "debate.pb.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace {

const char* storedName(debate::ClaimStatus s) {
    switch (s) {
        case debate::ClaimStatus::TRUE_CLAIM:  return "TRUE_CLAIM";
        case debate::ClaimStatus::FALSE_CLAIM: return "FALSE_CLAIM";
        default:                               return "UNDETERMINED";
    }
}

// Status comes from the move log, and from nowhere else.
//
// Nothing writes Claim.user_statuses any more. What is loaded from the
// database is whatever a claim's blob happened to hold when it was last
// serialized -- an old engine's leftovers, or nothing -- and is discarded
// here. Every debate has a log: new ones from their first ASSERT, old ones
// from MoveBackfill. The in-memory collection is what renders; nothing is
// written back.
void applyComputedStatuses(int debate_id,
                           debate::Collection& collection,
                           DebateWrapper& debateWrapper,
                           const CollectionFilter* filter) {
    const std::vector<debate::Move> moves = BuildCollection::MovesFor(debate_id, debateWrapper, filter);

    // By id, so the engine sees the same input in the same order every time
    // (the collection's maps iterate in an unspecified order).
    std::vector<debate::Claim> claims;
    claims.reserve(collection.claims_by_id().size());
    for (const int id : ordered::SortedClaimIds(collection)) {
        claims.push_back(collection.claims_by_id().at(id));
    }

    std::vector<debate::Relationship> relations;
    relations.reserve(collection.links_by_id().size());
    for (const int id : ordered::SortedLinkIds(collection)) {
        relations.push_back(collection.links_by_id().at(id));
    }

    // The engine is pure, so the id -> username mapping has to be supplied here.
    std::map<int, std::string> usernames;
    for (const auto& move : moves) {
        const int actor = move.actor_id();
        if (actor > 0 && !usernames.count(actor)) {
            usernames[actor] = debateWrapper.getUserProtobuf(actor).username();
        }
    }
    // A voice never makes a move itself, but it holds claims: the engine
    // must be able to name it.
    for (const auto& claim : claims) {
        const int voice = claim.voice_id();
        if (voice > 0 && !usernames.count(voice)) {
            usernames[voice] = debateWrapper.getUserProtobuf(voice).username();
        }
    }

    // A 1v1 match says itself what each player holds: nothing is inferred.
    if (filter != nullptr && filter->replaceStatuses) {
        for (auto& entry : *collection.mutable_claims_by_id()) {
            debate::Claim& claim = entry.second;
            claim.mutable_user_statuses()->clear();
            const auto it = filter->statuses.find(claim.id());
            if (it == filter->statuses.end()) continue;
            for (const auto& [name, status] : it->second) (*claim.mutable_user_statuses())[name] = status;
        }
        return;
    }

    const StatusEngine::LegacyResult computed =
        StatusEngine::computeLegacyStatuses(claims, relations, moves, usernames);

    // Each claim's map is REPLACED, never merged: a stale stored entry must
    // not survive wherever the engine produced nothing.
    for (auto& entry : *collection.mutable_claims_by_id()) {
        debate::Claim& claim = entry.second;
        claim.mutable_user_statuses()->clear();
        for (const auto& userEntry : computed.by_user) {
            auto claimIt = userEntry.second.find(claim.id());
            if (claimIt != userEntry.second.end()) {
                (*claim.mutable_user_statuses())[userEntry.first] = claimIt->second;
            }
        }
    }

    Log::debug("[StatusEngine] debate=" + std::to_string(debate_id) +
               " moves=" + std::to_string(moves.size()) +
               " claims=" + std::to_string(claims.size()) + " (statuses replayed from the log)");
}

}  // namespace

bool CollectionFilter::Keeps(const debate::Move& move) const {
	for (const int id : move.created_claim_ids()) {
		if (hiddenClaims.count(id)) return false;
	}
	for (const int id : move.created_relation_ids()) {
		if (hiddenRelations.count(id)) return false;
	}
	if (move.target_type() == debate::TARGET_CLAIM && hiddenClaims.count(move.target_id())) return false;
	if (move.target_type() != debate::TARGET_CLAIM && hiddenRelations.count(move.target_id())) return false;
	return true;
}

std::vector<debate::Move> BuildCollection::MovesFor(int debate_id, DebateWrapper& debateWrapper,
                                                    const CollectionFilter* filter) {
	std::vector<debate::Move> moves = debateWrapper.getMovesForDebate(debate_id);
	if (filter == nullptr) return moves;
	std::vector<debate::Move> kept;
	kept.reserve(moves.size() + filter->extraMoves.size());
	int lastSeq = 0;
	for (const auto& m : moves) {
		lastSeq = std::max(lastSeq, m.seq());
		if (filter->Keeps(m)) kept.push_back(m);
	}
	for (debate::Move m : filter->extraMoves) {
		m.set_seq(++lastSeq);
		kept.push_back(m);
	}
	return kept;
}

debate::Collection BuildCollection::BuildForDebateAndUsers(
	const int& debate_id,
	const std::vector<int>& users_involved_ids,
	DebateWrapper& debateWrapper,
	CollectionFilter* filter
) {
	debate::Collection collection;

	if (users_involved_ids.empty()) {
		return collection;
	}

	const std::vector<std::vector<uint8_t>> statementBlobs = debateWrapper.getStatementsForDebateAndCreators(debate_id, users_involved_ids);
	for (const auto& statementBlob : statementBlobs) {
		debate::Claim claim;
		if (claim.ParseFromArray(statementBlob.data(), static_cast<int>(statementBlob.size())) &&
		    (filter == nullptr || filter->hiddenClaims.count(claim.id()) == 0)) {
			(*collection.mutable_claims_by_id())[claim.id()] = claim;
		}
	}

	// Rows sharing a RELATION_ID collapse into ONE relation carrying every
	// from-claim, so the collection is keyed by RELATION id, not row id.
	const std::vector<RelationBuilder::LinkRow> linkRows =
		debateWrapper.getLinksForDebateAndCreators(debate_id, users_involved_ids);
	for (const auto& rel : RelationBuilder::fromLinkRows(
	         linkRows, debate_id, debateWrapper.getRelationTargets(debate_id))) {
		if (filter != nullptr) {
			bool hidden = rel.to_case() == debate::Relationship::kToClaimId && filter->hiddenClaims.count(rel.to_claim_id());
			for (const int from : rel.from_claim_ids()) hidden = hidden || filter->hiddenClaims.count(from) > 0;
			if (hidden) {
				filter->hiddenRelations.insert(rel.id());
				continue;
			}
		}
		(*collection.mutable_links_by_id())[rel.id()] = rel;
	}
	// A relation aimed at a hidden one (a step challenge on it) goes too.
	if (filter != nullptr) {
		for (bool more = true; more;) {
			more = false;
			for (auto it = collection.mutable_links_by_id()->begin(); it != collection.mutable_links_by_id()->end();) {
				const debate::Relationship& rel = it->second;
				if (rel.to_case() == debate::Relationship::kToRelationId && filter->hiddenRelations.count(rel.to_relation_id())) {
					filter->hiddenRelations.insert(rel.id());
					it = collection.mutable_links_by_id()->erase(it);
					more = true;
				} else {
					++it;
				}
			}
		}
	}

	Log::debug("[BuildCollection] Final collection for debate " + std::to_string(debate_id)
		+ ": claims=" + std::to_string(collection.claims_by_id().size())
		+ ", links=" + std::to_string(collection.links_by_id().size()));

	for (const auto& claimEntry : collection.claims_by_id()) {
		const debate::Claim& claim = claimEntry.second;
		Log::debug("[BuildCollection] claim id=" + std::to_string(claim.id())
			+ ", creator_id=" + std::to_string(claim.creator_id())
			+ ", sentence=\"" + claim.sentence() + "\"");
	}

	for (const auto& linkEntry : collection.links_by_id()) {
		const debate::Relationship::Link& link = linkEntry.second.link();
		Log::debug("[BuildCollection] link from=" + std::to_string(link.connect_from())
			+ ", to=" + std::to_string(link.connect_to())
			+ ", creator_id=" + std::to_string(link.creator_id())
			+ ", connection=\"" + link.connection() + "\"");
	}
    
	// Status is derived from the move log, not read from the database. This
	// rewrites the per-user statuses on the collection returned below.
	applyComputedStatuses(debate_id, collection, debateWrapper, filter);

	return collection;
}
