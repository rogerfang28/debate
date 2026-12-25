#include "DuelHandler.h"

#include <algorithm>
#include <set>
#include <vector>

#include "../MoveUserHandler/MoveUserHandler.h"
#include "../../../utils/AnonymousUser.h"
#include "../../../utils/Duel.h"
#include "../../../utils/Log.h"
#include "../../../utils/UsernamePolicy.h"

namespace {

using Kind = debate::DuelTurn::Kind;

std::string trimmed(const std::string& s) {
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return std::string();
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// What the match box shows the player: which confirm is open ("stop"), for
// which duel::Version, and why the last press did nothing (if it did).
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

std::set<int> claimIds(int debateId, DebateWrapper& dw) {
    std::set<int> ids;
    for (const auto& bytes : dw.getStatementsForDebate(debateId)) {
        debate::Claim c;
        if (c.ParseFromArray(bytes.data(), static_cast<int>(bytes.size())) && c.id() > 0) ids.insert(c.id());
    }
    return ids;
}

// The relation a claim was added with: the challenge it makes, or the
// support it gives to `parent`.
int relationFrom(int claimId, bool challenge, int parent, DebateWrapper& dw) {
    if (challenge) return dw.findOutgoingChallengeLink(claimId).id();
    const debate::Claim claim = dw.getClaimById(claimId);
    for (int i = 0; i < claim.link_ids_size(); ++i) {
        const debate::Relationship rel = dw.getLinkById(claim.link_ids(i));
        const auto& from = rel.from_claim_ids();
        if (rel.to_case() == debate::Relationship::kToClaimId && rel.to_claim_id() == parent &&
            std::find(from.begin(), from.end(), claimId) != from.end()) {
            return rel.id();
        }
    }
    return 0;
}

// The ordinary event `type`, as the player, with nothing else in it.
void runPlain(debate_event::EventType type, const debate_event::DebateEvent& from, const DuelHandler::Run& run) {
    debate_event::DebateEvent e;
    *e.mutable_user() = from.user();
    e.set_type(type);
    run(e);
}

// Closes whichever ordinary form is open, so a refusal is seen, not hidden
// behind it.
void closeForms(const debate_event::DebateEvent& from, const DuelHandler::Run& run) {
    runPlain(debate_event::CANCEL_CHALLENGE_CLAIM, from, run);
    runPlain(debate_event::CLOSE_ADD_CHILD_CLAIM, from, run);
    runPlain(debate_event::CANCEL_EDIT_CLAIM, from, run);
}

// The board with the turn being written on it.
duel::Board boardWithDraft(const debate::DuelState& s, int player) {
    duel::Board b;
    duel::Problems(s, player, &b);
    return b;
}

// The claim whose link to what it is on is relation `relationId`, or 0.
int claimOfRelation(const duel::Board& b, int relationId) {
    if (relationId <= 0) return 0;
    for (const auto& [claim, rel] : b.relation) {
        if (rel == relationId && claim > 0) return claim;
    }
    return 0;
}

// The move in the turn that wrote `claimId`, or nullptr.
const debate::DuelDraftMove* draftOf(const debate::DuelState& s, int claimId) {
    if (claimId <= 0) return nullptr;
    for (const auto& m : s.draft()) {
        if (m.claim_id() == claimId) return &m;
    }
    return nullptr;
}

// Why `m` couldn't go into the turn (a trial run, nothing changed), or "".
std::string tryDraft(const debate::DuelState& s, int userId, const debate::DuelDraftMove& m, int64_t now) {
    debate::DuelState trial = s;
    return duel::Draft(&trial, userId, m, now);
}

// Takes move `draftId` out of the turn. A challenge or reason goes with its
// claim, and with every move of the turn that hangs from it; none of them is
// ever sent.
void takeOut(debate::DuelState* s, int userId, int draftId, int64_t now, const debate_event::DebateEvent& from,
             const DuelHandler::Run& run) {
    const debate::DuelDraftMove* m = duel::FindDraft(s, draftId);
    if (m == nullptr) return;
    std::vector<int> drafts{draftId};
    std::set<int> claims;
    if (m->claim_id() > 0) claims.insert(m->claim_id());
    for (bool more = true; more;) {
        more = false;
        for (const auto& other : s->draft()) {
            if (other.claim_id() > 0 && claims.count(other.target_claim_id()) && !claims.count(other.claim_id())) {
                claims.insert(other.claim_id());
                drafts.push_back(other.id());
                more = true;
            }
        }
    }
    for (auto it = claims.rbegin(); it != claims.rend(); ++it) {
        debate_event::DebateEvent del;
        *del.mutable_user() = from.user();
        del.set_type(debate_event::DELETE_CHILD_CLAIM);
        del.mutable_delete_child_claim()->set_claim_id(*it);
        run(del);
        s->add_unsent_claim_ids(*it);
    }
    for (const int id : drafts) duel::Undraft(s, userId, id, now);
}

// Every match an ordinary press could land in: where the player stands, and
// whatever the event itself names. 0: none.
int matchOf(const debate_event::DebateEvent& event, int userId, DebateWrapper& dw) {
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
        if (DuelHandler::Load(id, &d, dw)) return id;
    }
    return 0;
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
        case debate_event::DUEL_DRAFT:
        case debate_event::DUEL_UNDRAFT:
        case debate_event::DUEL_END_TURN:
        case debate_event::DUEL_SETTINGS:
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

void DuelHandler::MakeDuel(int debateId, int defenderId, DebateWrapper& dw, const debate::DuelSettings* settings) {
    const std::vector<uint8_t> bytes = dw.getDebateProtobuf(debateId);
    debate::Debate d;
    if (bytes.empty() || !d.ParseFromArray(bytes.data(), static_cast<int>(bytes.size()))) return;
    *d.mutable_duel() = duel::Create(defenderId, d.root_claim_id(), duel::NewInviteCode());
    if (settings != nullptr) duel::SetSettings(d.mutable_duel(), defenderId, *settings);
    dw.updateDebateProtobuf(debateId, d);
}

DuelHandler::Outcome DuelHandler::Ordinary(const debate_event::DebateEvent& event, int userId, int64_t now,
                                           DebateWrapper& dw, DatabaseWrapper& db, const Run& run) {
    const int matchId = matchOf(event, userId, dw);
    if (matchId <= 0) return Outcome::kNotMatch;
    debate::Debate d;
    if (!Load(matchId, &d, dw)) return Outcome::kNotMatch;
    SettleAndSave(&d, now, dw, db);
    debate::DuelState* s = d.mutable_duel();
    const std::string turn = duel::TurnProblem(*s, userId, now);
    const user::User u = dw.getUserProtobuf(userId);
    const auto& info = u.engagement().debating_info();
    const int current = info.current_claim().id();

    auto refuse = [&](const std::string& why) {
        closeForms(event, run);
        setForm(userId, "", 0, why, dw);
        Log::info("[Duel] Match " + std::to_string(matchId) + ": refused event type " + std::to_string(event.type()) +
                  " from user " + std::to_string(userId) + ": " + why);
        return Outcome::kRefused;
    };
    auto save = [&] { dw.updateDebateProtobuf(matchId, d); };
    // A move as it would be, to check before a form opens or a claim is written.
    auto move = [&](Kind kind, int target, const std::string& words) {
        debate::DuelDraftMove m;
        m.set_kind(kind);
        m.set_target_claim_id(target);
        m.set_claim(words);
        return m;
    };
    // The challenge the player has picked: a step ("doesn't follow"), when
    // they came from an argument, else the claim they stand on.
    auto challengeMove = [&](const std::string& words, int linkId) {
        if (linkId > 0) {
            const int on = claimOfRelation(boardWithDraft(*s, userId), linkId);
            return move(debate::DuelTurn::CHALLENGE_STEP, on, words);
        }
        return move(debate::DuelTurn::CHALLENGE_CLAIM, current, words);
    };

    switch (event.type()) {
        // Closing a form never changes the match.
        case debate_event::CLOSE_ADD_CHILD_CLAIM:
        case debate_event::CANCEL_CHALLENGE_CLAIM:
        case debate_event::CLOSE_ADD_CHALLENGE:
        case debate_event::CANCEL_EDIT_CLAIM:
        case debate_event::REMOVE_CLAIM_TO_BE_CHALLENGED:
        case debate_event::REMOVE_LINK_TO_BE_CHALLENGED:
            return Outcome::kProceed;

        // Opening one: only in your turn, and only for a move you could make
        // (checked again, with the words, when it is sent).
        case debate_event::OPEN_ADD_CHILD_CLAIM: {
            if (!turn.empty()) return refuse(turn);
            const std::string problem = tryDraft(*s, userId, move(debate::DuelTurn::SUPPORT, current, "x"), now);
            if (!problem.empty()) return refuse(problem);
            setForm(userId, "", 0, "", dw);
            return Outcome::kProceed;
        }
        case debate_event::START_CHALLENGE_CLAIM:
        case debate_event::OPEN_ADD_CHALLENGE: {
            if (!turn.empty()) return refuse(turn);
            const int linkId = info.challenging_info().link_ids_size() > 0 ? info.challenging_info().link_ids(0) : 0;
            const std::string problem = tryDraft(*s, userId, challengeMove("x", linkId), now);
            if (!problem.empty()) return refuse(problem);
            setForm(userId, "", 0, "", dw);
            return Outcome::kProceed;
        }
        case debate_event::ADD_LINK_TO_BE_CHALLENGED: {
            if (!turn.empty()) return refuse(turn);
            const int linkId = event.add_link_to_be_challenged().link_id();
            const debate::DuelDraftMove m = challengeMove("x", linkId);
            if (m.target_claim_id() <= 0) return refuse("That argument isn't part of this match.");
            const std::string problem = tryDraft(*s, userId, m, now);
            if (!problem.empty()) return refuse(problem);
            setForm(userId, "", 0, "", dw);
            return Outcome::kProceed;
        }
        case debate_event::OPEN_CONCEDE_CHALLENGE:
            if (!turn.empty()) return refuse(turn);
            setForm(userId, "", 0, "", dw);
            return Outcome::kProceed;
        case debate_event::START_EDIT_CLAIM:
            if (!turn.empty()) return refuse(turn);
            if (draftOf(*s, current) == nullptr) return refuse("What you have sent stays as it is. You can change only moves not sent yet.");
            setForm(userId, "", 0, "", dw);
            return Outcome::kProceed;

        // A reason under one of your own claims.
        case debate_event::ADD_CHILD_CLAIM: {
            if (!turn.empty()) return refuse(turn);
            const auto& add = event.add_child_claim();
            debate::DuelDraftMove m = move(debate::DuelTurn::SUPPORT, current, trimmed(add.claim()));
            m.set_description(trimmed(add.description()));
            m.set_source_url(trimmed(add.source_url()));
            m.set_source_excerpt(trimmed(add.source_excerpt()));
            const std::string problem = tryDraft(*s, userId, m, now);
            if (!problem.empty()) return refuse(problem);
            debate_event::DebateEvent one = event;
            one.mutable_add_child_claim()->clear_extra_claims();
            one.mutable_add_child_claim()->clear_extra_descriptions();
            one.mutable_add_child_claim()->clear_voice();
            const std::set<int> before = claimIds(matchId, dw);
            run(one);
            int made = 0;
            for (const int id : claimIds(matchId, dw)) {
                if (!before.count(id)) made = std::max(made, id);
            }
            if (made <= 0) return refuse("That couldn't be saved. Try again.");
            m.set_claim_id(made);
            m.set_relation_id(relationFrom(made, false, current, dw));
            duel::Draft(s, userId, m, now);
            save();
            setForm(userId, "", 0, "", dw);
            return Outcome::kHandled;
        }

        // A challenge: of a claim, or of its step ("doesn't follow").
        case debate_event::SUBMIT_CHALLENGE_CLAIM: {
            if (!turn.empty()) return refuse(turn);
            const auto& c = event.submit_challenge_claim();
            const int linkId = info.challenging_info().link_ids_size() > 0 ? info.challenging_info().link_ids(0) : 0;
            debate::DuelDraftMove m = challengeMove(trimmed(c.challenge_sentence()), linkId);
            m.set_description(trimmed(c.challenge_description()));
            m.set_source_url(trimmed(c.source_url()));
            m.set_source_excerpt(trimmed(c.source_excerpt()));
            const std::string problem = tryDraft(*s, userId, m, now);
            if (!problem.empty()) return refuse(problem);
            debate_event::DebateEvent one = event;
            one.mutable_submit_challenge_claim()->clear_extra_sentences();
            one.mutable_submit_challenge_claim()->clear_extra_descriptions();
            one.mutable_submit_challenge_claim()->clear_voice();
            const std::set<int> before = claimIds(matchId, dw);
            run(one);
            int made = 0;
            for (const int id : claimIds(matchId, dw)) {
                if (!before.count(id)) made = std::max(made, id);
            }
            if (made <= 0) return refuse("That couldn't be saved. Try again.");
            m.set_claim_id(made);
            m.set_relation_id(relationFrom(made, true, m.target_claim_id(), dw));
            duel::Draft(s, userId, m, now);
            save();
            setForm(userId, "", 0, "", dw);
            return Outcome::kHandled;
        }

        // Giving way to a challenge: made when the turn ends, except for the
        // main claim, which ends the match at once.
        case debate_event::CONCEDE_CHALLENGE: {
            if (!turn.empty()) return refuse(turn);
            const int linkId = event.concede_challenge().challenge_link_id();
            const duel::Board board = duel::Read(*s);
            const int challenge = claimOfRelation(board, linkId);
            if (challenge <= 0 || !board.IsChallengeClaim(challenge)) return refuse("That challenge isn't part of this match.");
            if (board.ParentOf(challenge) == board.main && board.kind.at(challenge) == debate::DuelTurn::CHALLENGE_CLAIM &&
                userId == s->defender_id()) {
                const std::string problem = duel::ConcedeMainProblem(*s, userId, challenge, now);
                if (!problem.empty()) return refuse(problem);
                debate_event::DebateEvent plain = event;
                plain.mutable_concede_challenge()->clear_statement();
                run(plain);
                duel::ConcedeMain(s, userId, challenge, now);
                save();
                setForm(userId, "", 0, "", dw);
                Log::info("[Duel] Match " + std::to_string(matchId) + ": user " + std::to_string(userId) +
                          " conceded the main claim.");
                return Outcome::kHandled;
            }
            const std::string problem = duel::Draft(s, userId, move(debate::DuelTurn::CONCEDE, challenge, ""), now);
            if (!problem.empty()) return refuse(problem);
            save();
            runPlain(debate_event::CLOSE_ADD_CHILD_CLAIM, event, run);
            setForm(userId, "", 0, "", dw);
            return Outcome::kHandled;
        }

        // Taking back a move not sent yet; what was sent stays.
        case debate_event::DELETE_CURRENT_STATEMENT:
        case debate_event::DELETE_CHILD_CLAIM:
        case debate_event::DELETE_CHALLENGE: {
            if (!turn.empty()) return refuse(turn);
            const int claim = event.type() == debate_event::DELETE_CHILD_CLAIM ? event.delete_child_claim().claim_id()
                              : event.type() == debate_event::DELETE_CHALLENGE ? event.delete_challenge().challenge_id()
                                                                               : current;
            const debate::DuelDraftMove* m = draftOf(*s, claim);
            if (m == nullptr) return refuse("What you have sent stays in the match. You can take out only moves not sent yet.");
            takeOut(s, userId, m->id(), now, event, run);
            save();
            setForm(userId, "", 0, "", dw);
            return Outcome::kHandled;
        }

        // "Agree": one of the opponent's claims is true. Its step can still
        // be challenged ("true, but it doesn't follow").
        // "Withdraw" on your own claim: you give it up. Neither ends the
        // match; only the main claim does (Concede debate).
        case debate_event::ENDORSE_CLAIM:
        case debate_event::UNENDORSE_CLAIM: {
            if (!turn.empty()) return refuse(turn);
            const bool agree = event.type() == debate_event::ENDORSE_CLAIM;
            const int claim = agree ? event.endorse_claim().claim_id() : event.unendorse_claim().claim_id();
            const debate::DuelDraftMove* pendingMove = draftOf(*s, claim);
            if (pendingMove != nullptr) {
                return refuse("That move isn't sent yet. Take it out instead.");
            }
            const std::string problem =
                duel::Draft(s, userId, move(agree ? debate::DuelTurn::AGREE : debate::DuelTurn::GIVE_UP, claim, ""), now);
            if (!problem.empty()) return refuse(problem);
            save();
            setForm(userId, "", 0, "", dw);
            return Outcome::kHandled;
        }

        // Rewording a move not sent yet.
        case debate_event::SUBMIT_EDIT_CLAIM: {
            if (!turn.empty()) return refuse(turn);
            const debate::DuelDraftMove* old = draftOf(*s, current);
            if (old == nullptr) return refuse("What you have sent stays as it is. You can change only moves not sent yet.");
            debate::DuelDraftMove m = *old;
            m.set_claim(trimmed(event.submit_edit_claim().new_claim()));
            const std::string problem = tryDraft(*s, userId, m, now);
            if (!problem.empty()) return refuse(problem);
            debate_event::DebateEvent edit = event;
            run(edit);
            duel::Draft(s, userId, m, now);
            save();
            setForm(userId, "", 0, "", dw);
            return Outcome::kHandled;
        }

        default:
            return refuse(turn.empty() ? "That isn't a move in a 1v1 match." : turn);
    }
}

bool DuelHandler::CanAccept(int debateId, const std::string& inviteCode, DebateWrapper& dw) {
    debate::Debate d;
    return Load(debateId, &d, dw) && d.duel().phase() == debate::DuelState::WAITING && !inviteCode.empty() &&
           inviteCode == d.duel().invite_code();
}

void DuelHandler::SettleAndSave(debate::Debate* d, int64_t now, DebateWrapper& dw, DatabaseWrapper& db) {
    if (!duel::Settle(d->mutable_duel(), now)) return;
    dw.updateDebateProtobuf(d->id(), *d);
    // On record as time running out, not as a concession. A turn that only
    // passed on (the match's settings) is in the match's own record.
    if (d->duel().ending() != debate::DuelState::DID_NOT_ANSWER) return;
    const debate::DuelTurn& last = d->duel().turns(d->duel().turns_size() - 1);
    db.moves.appendMove(d->id(), last.actor_id(), "TIMEOUT", "claim",
                        last.target_claim_id() > 0 ? last.target_claim_id() : d->root_claim_id(), "");
    Log::info("[Duel] Match " + std::to_string(d->id()) + ": user " + std::to_string(last.actor_id()) +
              " didn't answer in time.");
}

void DuelHandler::Handle(const debate_event::DebateEvent& event, int userId, int64_t now, DebateWrapper& dw,
                         DatabaseWrapper& db, const Run& run) {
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

    if (event.type() == debate_event::DUEL_SETTINGS) {
        debate::DuelSettings x;
        x.set_turn_seconds(action.turn_seconds());
        x.set_timeout_passes(action.timeout_passes());
        x.set_answers_optional(action.answers_optional());
        x.set_challenges_per_turn(action.challenges_per_turn());
        x.set_turn_limit(action.turn_limit());
        x.set_defender_first(action.defender_first());
        const std::string problem = duel::SetSettings(s, userId, x);
        if (problem.empty()) dw.updateDebateProtobuf(debateId, d);
        setForm(userId, "", 0, problem.empty() ? "Saved. The match will be played this way." : problem, dw);
        return;
    }

    if (event.type() == debate_event::DUEL_JOIN) {
        const std::string problem = anonymous_user::IsAnonymousUsername(db.users.getUsername(userId))
            ? std::string("Sign in to accept the match.")
            : duel::Join(s, userId, action.invite_code(), now);
        if (problem.empty()) {
            dw.updateDebateProtobuf(debateId, d);
            dw.addMemberToDebate(debateId, userId);
            setForm(s->defender_id(), "", 0, "", dw);  // "Saved." is old news
            Log::info("[Duel] Match " + std::to_string(debateId) + ": user " + std::to_string(userId) + " joined.");
        }
        setForm(userId, "", 0, problem, dw);
        return;
    }

    // From a page drawn before the last change, or the second of a double
    // press: the page that comes back shows how things stand.
    if (action.turn() != duel::Version(*s)) {
        setForm(userId, "", 0, s->phase() == debate::DuelState::OVER ? "" : "The match has moved on. This is where it is now.", dw);
        return;
    }

    // The turn's concessions, made the ordinary way, in publishing order.
    auto concede = [&](const debate::DuelState& before) {
        const duel::Board board = duel::Read(before);
        for (const int i : duel::PublishOrder(before)) {
            const auto& m = before.draft(i);
            if (m.kind() != debate::DuelTurn::CONCEDE) continue;
            const auto rel = board.relation.find(m.target_claim_id());
            if (rel == board.relation.end() || rel->second <= 0) continue;
            debate_event::DebateEvent e;
            *e.mutable_user() = event.user();
            e.set_type(debate_event::CONCEDE_CHALLENGE);
            e.mutable_concede_challenge()->set_challenge_link_id(rel->second);
            run(e);
        }
    };

    // The turn's agreements, made the ordinary way ("Agree"), for the log.
    auto agree = [&](const debate::DuelState& before) {
        for (const int i : duel::PublishOrder(before)) {
            const auto& m = before.draft(i);
            if (m.kind() != debate::DuelTurn::AGREE) continue;
            debate_event::DebateEvent e;
            *e.mutable_user() = event.user();
            e.set_type(debate_event::ENDORSE_CLAIM);
            e.mutable_endorse_claim()->set_claim_id(m.target_claim_id());
            run(e);
        }
    };

    switch (event.type()) {
        case debate_event::DUEL_CONCEDE: {
            // Concede debate: either player, in their turn, after the page's
            // own confirm. Ends it at once.
            const std::string problem = duel::ConcedeDebate(s, userId, now);
            if (problem.empty()) {
                dw.updateDebateProtobuf(debateId, d);
                Log::info("[Duel] Match " + std::to_string(debateId) + ": user " + std::to_string(userId) +
                          " conceded the debate.");
            }
            setForm(userId, "", 0, problem, dw);
            return;
        }

        case debate_event::DUEL_PICK: {
            // Only the "no further challenge" confirm ("back" closes it).
            std::string problem = duel::TurnProblem(*s, userId, now);
            if (problem.empty() && action.option() == "stop") problem = duel::StopProblem(*s, userId, now);
            const bool open = problem.empty() && action.option() == "stop";
            setForm(userId, open ? "stop" : "", duel::Version(*s), problem, dw);
            return;
        }

        case debate_event::DUEL_UNDRAFT: {
            std::string problem = duel::TurnProblem(*s, userId, now);
            if (problem.empty() && duel::FindDraft(s, action.draft_id()) == nullptr) problem = "That move isn't in your turn any more.";
            if (problem.empty()) {
                takeOut(s, userId, action.draft_id(), now, event, run);
                dw.updateDebateProtobuf(debateId, d);
            }
            setForm(userId, "", 0, problem, dw);
            return;
        }

        case debate_event::DUEL_END_TURN: {
            const std::string problem = duel::EndTurnProblem(*s, userId, now);
            if (problem.empty()) {
                const debate::DuelState before = *s;
                concede(before);
                agree(before);
                for (const int i : duel::PublishOrder(before)) {
                    const auto& m = before.draft(i);
                    if (duel::Writes(m.kind()) && m.claim_id() <= 0) continue;
                    duel::Record(s, userId, m, m.claim_id(), m.relation_id(), now);
                }
                duel::FinishTurn(s, userId, now);
                dw.updateDebateProtobuf(debateId, d);
                Log::info("[Duel] Match " + std::to_string(debateId) + ": user " + std::to_string(userId) +
                          " ended turn " + std::to_string(d.duel().turn_number()) + ".");
                setForm(userId, "", 0, "", dw);
                return;
            }
            // Refused: the page says what is in the way, live, until it isn't
            // (rather than a notice gone at the next press).
            setForm(userId, "", 0, "", dw);
            user::User u = dw.getUserProtobuf(userId);
            u.mutable_engagement()->mutable_debating_info()->set_duel_tried(
                std::to_string(debateId) + ":" + std::to_string(s->turn_number()));
            dw.updateUserProtobuf(userId, u);
            return;
        }

        case debate_event::DUEL_STOP: {
            const std::string problem = duel::StopProblem(*s, userId, now);
            if (problem.empty()) {
                const debate::DuelState before = *s;
                concede(before);
                agree(before);
                for (const int i : duel::PublishOrder(before)) duel::Record(s, userId, before.draft(i), 0, 0, now);
                duel::Stop(s, userId, now);
                dw.updateDebateProtobuf(debateId, d);
                db.moves.appendMove(debateId, userId, "REST", "claim", d.root_claim_id(), "");
            }
            setForm(userId, "", 0, problem, dw);
            return;
        }

        default:
            // DUEL_CHALLENGE and DUEL_DRAFT belong to pages before the match
            // was played on the debate page.
            return;
    }
}

bool DuelHandler::FilterFor(int debateId, int viewerId, int64_t now, DebateWrapper& dw, CollectionFilter* out) {
    debate::Debate d;
    if (!Load(debateId, &d, dw)) return false;
    debate::DuelState s = d.duel();
    duel::Settle(&s, now);
    out->hiddenClaims = duel::HiddenFrom(s, viewerId);
    const bool writing = viewerId > 0 && viewerId == s.turn_user_id() && s.phase() == debate::DuelState::ACTIVE;

    // What each player holds, as the match reads it (the writer's page with
    // their turn counted): a player holds their own claims until they give
    // them up, and the opponent's they agreed with. Nothing else -- not
    // "false" for having challenged it, and nothing passed up or down.
    {
        duel::Board board;
        if (writing) duel::Problems(s, viewerId, &board);
        else board = duel::Read(s);
        std::map<int, std::string> names;
        auto nameOf = [&](int id) {
            auto it = names.find(id);
            if (it == names.end()) it = names.emplace(id, id > 0 ? dw.getUserProtobuf(id).username() : "").first;
            return it->second;
        };
        out->replaceStatuses = true;
        for (const auto& [claim, owner] : board.owner) {
            if (claim <= 0) continue;
            const std::string ownerName = nameOf(owner);
            if (!ownerName.empty()) {
                out->statuses[claim][ownerName] = board.given.count(claim) > 0 ? debate::ClaimStatus::FALSE_CLAIM
                                                                               : debate::ClaimStatus::TRUE_CLAIM;
            }
            const auto agreed = board.agreedBy.find(claim);
            if (agreed == board.agreedBy.end()) continue;
            for (const int by : agreed->second) {
                if (!nameOf(by).empty()) out->statuses[claim][nameOf(by)] = debate::ClaimStatus::TRUE_CLAIM;
            }
        }
    }
    if (!writing) return true;
    // The writer's own concessions, as the move the log will have for each.
    const duel::Board board = duel::Read(s);
    for (const auto& m : s.draft()) {
        if (m.kind() != debate::DuelTurn::CONCEDE) continue;
        const int c = m.target_claim_id();
        const auto rel = board.relation.find(c);
        if (rel == board.relation.end() || rel->second <= 0) continue;
        const debate::Relationship conceded = dw.getLinkById(rel->second);
        debate::Move move;
        move.set_debate_id(debateId);
        move.set_actor_id(viewerId);
        move.set_type(debate::CONCEDE);
        move.set_target_type(debate::TARGET_CLAIM);
        move.set_target_id(board.ParentOf(c));
        move.set_payload("{\"challenge_relation_id\":" + std::to_string(rel->second) +
                         ",\"challenging_claim_id\":" + std::to_string(c) +
                         (conceded.to_case() == debate::Relationship::kToRelationId
                              ? ",\"to_relation_id\":" + std::to_string(conceded.to_relation_id())
                              : std::string()) +
                         "}");
        out->extraMoves.push_back(move);
    }
    return true;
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
    // The turn being written is the writer's alone, until they end it.
    if (viewerId <= 0 || viewerId != d.duel().turn_user_id()) out->mutable_state()->clear_draft();
    // The names the players see (display names, else usernames).
    out->set_defender_name(username_policy::DisplayName(db.users.getDisplayName(d.duel().defender_id())));
    if (d.duel().attacker_id() > 0) {
        out->set_attacker_name(username_policy::DisplayName(db.users.getDisplayName(d.duel().attacker_id())));
    }
    out->set_now(now);
    return true;
}
