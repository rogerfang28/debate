#include "DuelHandler.h"

#include <algorithm>
#include <vector>

#include "../MoveUserHandler/MoveUserHandler.h"
#include "../../../utils/AnonymousUser.h"
#include "../../../utils/Duel.h"
#include "../../../utils/Log.h"

namespace {

constexpr size_t kMaxClaim = 500;
constexpr size_t kMaxText = 4000;

std::string trimmed(const std::string& s) {
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return std::string();
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// What the player sees on their page: which answer form is open, and why the
// last press did nothing (if it did).
void setForm(int userId, const std::string& pick, int turn, const std::string& notice, DebateWrapper& dw) {
    user::User u = dw.getUserProtobuf(userId);
    auto* info = u.mutable_engagement()->mutable_debating_info();
    info->set_duel_pick(pick);
    info->set_duel_pick_turn(turn);
    info->set_duel_notice(notice);
    dw.updateUserProtobuf(userId, u);
}

int debateOfLink(int linkId, DebateWrapper& dw) {
    return linkId > 0 ? dw.getLinkById(linkId).link().debate_id() : 0;
}

}  // namespace

std::unique_lock<std::recursive_mutex> DuelHandler::Lock() {
    static std::recursive_mutex mutex;
    return std::unique_lock<std::recursive_mutex>(mutex);
}

bool DuelHandler::IsDuelEvent(debate_event::EventType type) {
    switch (type) {
        case debate_event::DUEL_JOIN:
        case debate_event::DUEL_PICK:
        case debate_event::DUEL_CHALLENGE:
        case debate_event::DUEL_CONCEDE:
        case debate_event::DUEL_STOP:
            return true;
        default:
            return false;
    }
}

bool DuelHandler::Load(int debateId, debate::Debate* out, DebateWrapper& dw) {
    if (debateId <= 0) return false;
    const std::vector<uint8_t> bytes = dw.getDebateProtobuf(debateId);
    return !bytes.empty() && out->ParseFromArray(bytes.data(), static_cast<int>(bytes.size())) && duel::IsDuel(*out);
}

void DuelHandler::MakeDuel(int debateId, int defenderId, DebateWrapper& dw) {
    const std::vector<uint8_t> bytes = dw.getDebateProtobuf(debateId);
    debate::Debate d;
    if (bytes.empty() || !d.ParseFromArray(bytes.data(), static_cast<int>(bytes.size()))) return;
    *d.mutable_duel() = duel::Create(defenderId, d.root_claim_id(), duel::NewInviteCode());
    dw.updateDebateProtobuf(debateId, d);
}

bool DuelHandler::BlocksOrdinaryChange(const debate_event::DebateEvent& event, int userId, DebateWrapper& dw) {
    const user::User u = dw.getUserProtobuf(userId);
    const auto& info = u.engagement().debating_info();

    // Every debate this event could land in: where the player stands, and
    // whatever the event itself names.
    std::vector<int> debates;
    if (u.engagement().current_action() == user_engagement::ACTION_DEBATING) debates.push_back(info.debate_id());
    std::vector<int> claims{info.current_claim().id()};
    std::vector<int> links;
    switch (event.type()) {
        case debate_event::JOIN_DEBATE: debates.push_back(event.join_debate().debate_id()); break;
        case debate_event::LEAVE_DEBATE: debates.push_back(event.leave_debate().debate_id()); break;
        case debate_event::DELETE_CHILD_CLAIM: claims.push_back(event.delete_child_claim().claim_id()); break;
        case debate_event::DELETE_CHALLENGE: claims.push_back(event.delete_challenge().challenge_id()); break;
        case debate_event::ENDORSE_CLAIM: claims.push_back(event.endorse_claim().claim_id()); break;
        case debate_event::UNENDORSE_CLAIM: claims.push_back(event.unendorse_claim().claim_id()); break;
        case debate_event::DISAGREE_CLAIM: claims.push_back(event.disagree_claim().claim_id()); break;
        case debate_event::ADD_CLAIM_TO_BE_CHALLENGED:
            claims.push_back(event.add_claim_to_be_challenged().claim_id());
            break;
        case debate_event::CONNECT_FROM_CLAIM: claims.push_back(event.connect_from_claim().from_claim_id()); break;
        case debate_event::CONNECT_TO_CLAIM: claims.push_back(event.connect_to_claim().to_claim_id()); break;
        case debate_event::SUBMIT_CONNECT_CLAIMS:
            claims.push_back(info.connecting_info().from_claim_id());
            claims.push_back(info.connecting_info().to_claim_id());
            break;
        case debate_event::SUBMIT_CHALLENGE_CLAIM:
            for (const int id : info.challenging_info().link_ids()) links.push_back(id);
            break;
        case debate_event::DELETE_LINK: links.push_back(event.delete_link().link_id()); break;
        case debate_event::ADD_LINK_TO_BE_CHALLENGED:
            links.push_back(event.add_link_to_be_challenged().link_id());
            break;
        case debate_event::CONCEDE_CHALLENGE: links.push_back(event.concede_challenge().challenge_link_id()); break;
        default: break;
    }
    for (const int id : claims) {
        if (id > 0) debates.push_back(dw.findDebateId(id));
    }
    for (const int id : links) debates.push_back(debateOfLink(id, dw));
    std::sort(debates.begin(), debates.end());
    debates.erase(std::unique(debates.begin(), debates.end()), debates.end());
    for (const int id : debates) {
        debate::Debate d;
        if (Load(id, &d, dw)) return true;
    }
    return false;
}

bool DuelHandler::CanAccept(int debateId, const std::string& inviteCode, DebateWrapper& dw) {
    debate::Debate d;
    return Load(debateId, &d, dw) && d.duel().phase() == debate::DuelState::WAITING && !inviteCode.empty() &&
           inviteCode == d.duel().invite_code();
}

void DuelHandler::SettleAndSave(debate::Debate* d, int64_t now, DebateWrapper& dw, DatabaseWrapper& db) {
    if (!duel::Settle(d->mutable_duel(), now)) return;
    dw.updateDebateProtobuf(d->id(), *d);
    // On record as time running out, not as a concession.
    const debate::DuelTurn& last = d->duel().turns(d->duel().turns_size() - 1);
    db.moves.appendMove(d->id(), last.actor_id(), "TIMEOUT", "claim",
                        last.target_claim_id() > 0 ? last.target_claim_id() : d->root_claim_id(), "");
    Log::info("[Duel] Match " + std::to_string(d->id()) + ": user " + std::to_string(last.actor_id()) +
              " didn't answer in time.");
}

void DuelHandler::Handle(const debate_event::DebateEvent& event, int userId, int64_t now, DebateWrapper& dw,
                         DatabaseWrapper& db, const std::function<void(debate_event::DebateEvent&)>& run) {
    const debate_event::DuelAction& action = event.duel_action();
    const int debateId = action.debate_id();
    debate::Debate d;
    if (!Load(debateId, &d, dw)) return;

    // The press may come from a tab the player left open on this match while
    // they were reading something else: they are in this match now.
    {
        const user::User u = dw.getUserProtobuf(userId);
        if (u.engagement().current_action() != user_engagement::ACTION_DEBATING ||
            u.engagement().debating_info().debate_id() != debateId) {
            if (!MoveUserHandler::EnterDebate(debateId, userId, dw)) return;
        }
    }
    SettleAndSave(&d, now, dw, db);
    debate::DuelState* s = d.mutable_duel();

    if (event.type() == debate_event::DUEL_JOIN) {
        const std::string problem = anonymous_user::IsAnonymousUsername(db.users.getUsername(userId))
            ? std::string("Sign in to accept the match.")
            : duel::Join(s, userId, action.invite_code(), now);
        if (problem.empty()) {
            dw.updateDebateProtobuf(debateId, d);
            dw.addMemberToDebate(debateId, userId);
            Log::info("[Duel] Match " + std::to_string(debateId) + ": user " + std::to_string(userId) + " joined.");
        }
        setForm(userId, "", 0, problem, dw);
        return;
    }

    // From a page drawn before the last turn, or the second of a double press:
    // the page that comes back shows how things stand.
    if (action.turn() != s->turns_size()) {
        setForm(userId, "", 0, s->phase() == debate::DuelState::OVER ? "" : "The match has moved on. This is where it is now.", dw);
        return;
    }

    switch (event.type()) {
        case debate_event::DUEL_PICK: {
            const std::string& option = action.option();
            std::string problem;
            if (option == "claim" || option == "step") {
                problem = duel::ChallengeProblem(*s, userId, option == "step", now);
            } else if (option == "concede") {
                problem = duel::ConcedeProblem(*s, userId, now);
            } else if (option == "stop") {
                problem = duel::StopProblem(*s, userId, now);
            }
            const bool known = option == "claim" || option == "step" || option == "concede" || option == "stop";
            setForm(userId, problem.empty() && known ? option : "", s->turns_size(), problem, dw);
            return;
        }

        case debate_event::DUEL_CHALLENGE: {
            const std::string form = action.on_step() ? "step" : "claim";
            const std::string claim = trimmed(action.claim());
            const std::string why = trimmed(action.description());
            const std::string quote = trimmed(action.source_excerpt());
            std::string problem = duel::ChallengeProblem(*s, userId, action.on_step(), now);
            const bool allowed = problem.empty();
            if (allowed && claim.empty()) {
                problem = "Write your challenge first.";
            } else if (allowed && (claim.size() > kMaxClaim || why.size() > kMaxText || quote.size() > kMaxText ||
                                   action.source_url().size() > 2048)) {
                problem = "That is too long. Keep the challenge to a sentence or two and put the rest under it.";
            }
            if (!problem.empty()) {
                setForm(userId, allowed ? form : "", s->turns_size(), problem, dw);
                return;
            }

            // Stand the player on the claim they are answering, with the step
            // picked when it is the step they challenge; the rest is the
            // ordinary challenge.
            const int target = duel::AnswerTarget(*s);
            const debate::DuelTurn* open = duel::OpenChallenge(*s);
            {
                user::User u = dw.getUserProtobuf(userId);
                auto* info = u.mutable_engagement()->mutable_debating_info();
                info->mutable_current_claim()->set_id(target);
                info->mutable_challenging_info()->clear_claim_ids();
                info->mutable_challenging_info()->clear_link_ids();
                if (action.on_step()) info->mutable_challenging_info()->add_link_ids(open->relation_id());
                dw.updateUserProtobuf(userId, u);
            }
            debate_event::DebateEvent submit;
            *submit.mutable_user() = event.user();
            submit.set_type(debate_event::SUBMIT_CHALLENGE_CLAIM);
            auto* c = submit.mutable_submit_challenge_claim();
            c->set_challenge_sentence(claim);
            c->set_challenge_description(why);
            c->set_source_url(trimmed(action.source_url()));
            c->set_source_excerpt(quote);
            run(submit);

            const int made = dw.getUserProtobuf(userId).engagement().debating_info().current_claim().id();
            const int relation = made > 0 && made != target ? dw.findOutgoingChallengeLink(made).id() : 0;
            problem = duel::Challenge(s, userId, action.on_step(), made != target ? made : 0, relation, now);
            if (problem.empty()) dw.updateDebateProtobuf(debateId, d);
            setForm(userId, problem.empty() ? "" : form, s->turns_size(), problem, dw);
            return;
        }

        case debate_event::DUEL_CONCEDE: {
            const std::string problem = duel::ConcedeProblem(*s, userId, now);
            if (problem.empty()) {
                debate_event::DebateEvent concede;
                *concede.mutable_user() = event.user();
                concede.set_type(debate_event::CONCEDE_CHALLENGE);
                concede.mutable_concede_challenge()->set_challenge_link_id(duel::OpenChallenge(*s)->relation_id());
                run(concede);
                duel::Concede(s, userId, now);
                dw.updateDebateProtobuf(debateId, d);
            }
            setForm(userId, "", 0, problem, dw);
            return;
        }

        case debate_event::DUEL_STOP: {
            const std::string problem = duel::Stop(s, userId, now);
            if (problem.empty()) {
                dw.updateDebateProtobuf(debateId, d);
                db.moves.appendMove(debateId, userId, "REST", "claim", d.root_claim_id(), "");
            }
            setForm(userId, "", 0, problem, dw);
            return;
        }

        default:
            return;
    }
}

bool DuelHandler::FillPage(int debateId, int viewerId, int64_t now, moderator_to_vr::DuelPage* out,
                           DebateWrapper& dw, DatabaseWrapper& db) {
    debate::Debate d;
    if (!Load(debateId, &d, dw)) return false;
    SettleAndSave(&d, now, dw, db);
    out->set_debate_id(debateId);
    *out->mutable_state() = d.duel();
    out->set_invited(d.duel().phase() == debate::DuelState::WAITING && !duel::RequestedInvite().empty() &&
                     duel::RequestedInvite() == d.duel().invite_code());
    // The link is the defender's to give out; no one else is sent the code.
    if (viewerId != d.duel().defender_id()) out->mutable_state()->clear_invite_code();
    out->set_defender_name(db.users.getUsername(d.duel().defender_id()));
    if (d.duel().attacker_id() > 0) out->set_attacker_name(db.users.getUsername(d.duel().attacker_id()));
    out->set_now(now);
    return true;
}
