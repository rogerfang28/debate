#pragma once
// The rules of a 1v1 match (debate.DuelState), and nothing else: no database,
// no page, no clock of its own -- every function is told what time it is.
//
//   * The defender holds the main claim. The attacker makes the first challenge.
//   * At most one challenge is open at a time, and the player it is against has
//     to answer it before anything else: challenge it back, challenge its step,
//     or concede.
//   * Somebody always has to move, and has kAnswerSeconds to do it. Running out
//     of time ends the match as "didn't answer". That says nothing about who
//     was right, and it is never recorded as a concession.
//   * Conceding settles that exchange only. The player who conceded moves next:
//     giving up a reply puts the challenge it was replying to back in front of
//     them, and when nothing is left open the attacker challenges the main claim
//     again or says they have no further challenge.
//   * The match ends when the main claim is conceded, the attacker has no
//     further challenge, or somebody didn't answer.
//
// Ordinary debates have no DuelState and never come here.

#include <cstdint>
#include <cstdlib>
#include <random>
#include <string>

#include "debate.pb.h"

namespace duel {

constexpr int64_t kAnswerSeconds = 48 * 60 * 60;

// 48 hours. DEBATE_DUEL_ANSWER_SECONDS shortens it on a test server.
inline int64_t AnswerSeconds() {
    const char* value = std::getenv("DEBATE_DUEL_ANSWER_SECONDS");
    const long long asked = value != nullptr ? std::atoll(value) : 0;
    return asked > 0 ? static_cast<int64_t>(asked) : kAnswerSeconds;
}

// For the request being answered on this thread: the invite code in the
// reader's address (?join=...). Set by the request handler. (A function, not an
// inline thread_local string: MinGW emits that one's initialiser twice.)
inline std::string& RequestedInvite() {
    static thread_local std::string code;
    return code;
}

inline bool IsDuel(const debate::Debate& d) { return d.has_duel(); }

// 128 random bits as hex: not guessable from the debate's number.
inline std::string NewInviteCode() {
    std::random_device rd;
    std::string code;
    for (int i = 0; i < 4; ++i) {
        uint32_t word = rd();
        for (int j = 0; j < 8; ++j, word >>= 4) code += "0123456789abcdef"[word & 15u];
    }
    return code;
}

inline debate::DuelState Create(int defenderId, int mainClaimId, const std::string& inviteCode) {
    debate::DuelState s;
    s.set_defender_id(defenderId);
    s.set_main_claim_id(mainClaimId);
    s.set_invite_code(inviteCode);
    s.set_phase(debate::DuelState::WAITING);
    return s;
}

inline bool IsPlayer(const debate::DuelState& s, int userId) {
    return userId > 0 && (userId == s.defender_id() || userId == s.attacker_id());
}

inline int OpponentOf(const debate::DuelState& s, int userId) {
    return userId == s.defender_id() ? s.attacker_id() : s.defender_id();
}

// The challenge that made `claimId`, or null (the main claim is not one).
inline const debate::DuelTurn* ChallengeBy(const debate::DuelState& s, int claimId) {
    if (claimId <= 0) return nullptr;
    for (const auto& t : s.turns()) {
        if ((t.kind() == debate::DuelTurn::CHALLENGE_CLAIM || t.kind() == debate::DuelTurn::CHALLENGE_STEP) &&
            t.claim_id() == claimId) {
            return &t;
        }
    }
    return nullptr;
}

inline const debate::DuelTurn* OpenChallenge(const debate::DuelState& s) {
    return s.phase() == debate::DuelState::ACTIVE ? ChallengeBy(s, s.open_claim_id()) : nullptr;
}

inline debate::DuelTurn* AddTurn(debate::DuelState* s, int actorId, debate::DuelTurn::Kind kind, int64_t now) {
    debate::DuelTurn* t = s->add_turns();
    t->set_actor_id(actorId);
    t->set_kind(kind);
    t->set_at(now);
    return t;
}

inline void PassTo(debate::DuelState* s, int userId, int64_t now) {
    s->set_turn_user_id(userId);
    s->set_deadline(now + AnswerSeconds());
}

inline void End(debate::DuelState* s, debate::DuelState::Ending ending, int byUserId, int64_t at) {
    s->set_phase(debate::DuelState::OVER);
    s->set_ending(ending);
    s->set_ended_by(byUserId);
    s->set_ended_at(at);
    s->set_turn_user_id(0);
    s->set_deadline(0);
}

// Ends the match if whoever had to move has run out of time. True if it did.
// Call before reading or changing a match: the clock does not need anybody to
// have had the page open when it ran out.
inline bool Settle(debate::DuelState* s, int64_t now) {
    if (s->phase() != debate::DuelState::ACTIVE || s->deadline() <= 0 || now < s->deadline()) return false;
    const int late = s->turn_user_id();
    const int64_t at = s->deadline();
    debate::DuelTurn* t = AddTurn(s, late, debate::DuelTurn::NO_ANSWER, at);
    t->set_target_claim_id(s->open_claim_id());
    End(s, debate::DuelState::DID_NOT_ANSWER, late, at);
    return true;
}

// Each of these returns "" and changes the match, or returns why not (words
// for the player) and changes nothing.

inline std::string Join(debate::DuelState* s, int userId, const std::string& code, int64_t now) {
    if (s->phase() != debate::DuelState::WAITING) return "This match already has two players.";
    if (userId <= 0) return "Sign in to accept the match.";
    if (userId == s->defender_id()) return "You can't play against yourself. Send the invite link to someone else.";
    if (code.empty() || code != s->invite_code()) return "You need the invite link to join this match.";
    s->set_attacker_id(userId);
    s->set_phase(debate::DuelState::ACTIVE);
    s->set_open_claim_id(0);
    PassTo(s, userId, now);
    return "";
}

// Whether `userId` may move at all right now.
inline std::string TurnProblem(const debate::DuelState& s, int userId, int64_t now) {
    if (!IsPlayer(s, userId)) return "Only the two players can move in this match.";
    if (s.phase() == debate::DuelState::WAITING) return "The match starts when your opponent joins.";
    if (s.phase() != debate::DuelState::ACTIVE) return "This match is over.";
    if (s.deadline() > 0 && now >= s.deadline()) return "The time to answer has run out.";
    if (userId != s.turn_user_id()) return "It isn't your turn.";
    return "";
}

// The claim a challenge by the player to move is against: the open challenge,
// or the main claim when nothing is open.
inline int AnswerTarget(const debate::DuelState& s) {
    return s.open_claim_id() > 0 ? s.open_claim_id() : s.main_claim_id();
}

inline std::string ChallengeProblem(const debate::DuelState& s, int userId, bool onStep, int64_t now) {
    const std::string turn = TurnProblem(s, userId, now);
    if (!turn.empty()) return turn;
    if (onStep && s.open_claim_id() <= 0) return "The main claim isn't an argument for anything, so challenge the claim.";
    return "";
}

// `claimId` / `relationId`: the challenge as it was just stored.
inline std::string Challenge(debate::DuelState* s, int userId, bool onStep, int claimId, int relationId, int64_t now) {
    const std::string problem = ChallengeProblem(*s, userId, onStep, now);
    if (!problem.empty()) return problem;
    if (claimId <= 0 || relationId <= 0) return "That couldn't be saved. Please try again.";
    debate::DuelTurn* t = AddTurn(s, userId,
        onStep ? debate::DuelTurn::CHALLENGE_STEP : debate::DuelTurn::CHALLENGE_CLAIM, now);
    t->set_claim_id(claimId);
    t->set_relation_id(relationId);
    t->set_target_claim_id(AnswerTarget(*s));
    s->set_open_claim_id(claimId);
    PassTo(s, OpponentOf(*s, userId), now);
    return "";
}

inline std::string ConcedeProblem(const debate::DuelState& s, int userId, int64_t now) {
    const std::string turn = TurnProblem(s, userId, now);
    if (!turn.empty()) return turn;
    return OpenChallenge(s) == nullptr ? "There is no open challenge to concede." : "";
}

inline std::string Concede(debate::DuelState* s, int userId, int64_t now) {
    const std::string problem = ConcedeProblem(*s, userId, now);
    if (!problem.empty()) return problem;
    const debate::DuelTurn open = *OpenChallenge(*s);  // a copy: turns grows below
    const int given = open.target_claim_id();
    debate::DuelTurn* t = AddTurn(s, userId, debate::DuelTurn::CONCEDE, now);
    t->set_relation_id(open.relation_id());
    t->set_target_claim_id(given);
    t->set_on_step(open.kind() == debate::DuelTurn::CHALLENGE_STEP);

    if (given == s->main_claim_id()) {
        s->set_open_claim_id(0);
        End(s, debate::DuelState::MAIN_CLAIM_CONCEDED, userId, now);
        return "";
    }
    // What was given up was itself a challenge, made by the player conceding.
    // What it was against stands again: a challenge they must now answer some
    // other way, or (the attacker's, against the main claim) nothing open.
    const debate::DuelTurn* lost = ChallengeBy(*s, given);
    const int back = lost != nullptr ? lost->target_claim_id() : s->main_claim_id();
    s->set_open_claim_id(back == s->main_claim_id() ? 0 : back);
    PassTo(s, userId, now);
    return "";
}

inline std::string StopProblem(const debate::DuelState& s, int userId, int64_t now) {
    const std::string turn = TurnProblem(s, userId, now);
    if (!turn.empty()) return turn;
    if (userId != s.attacker_id()) return "Only the attacker can end the match this way.";
    if (s.open_claim_id() > 0) return "Answer the open challenge first.";
    return "";
}

// "I have no further challenge."
inline std::string Stop(debate::DuelState* s, int userId, int64_t now) {
    const std::string problem = StopProblem(*s, userId, now);
    if (!problem.empty()) return problem;
    AddTurn(s, userId, debate::DuelTurn::NO_MORE, now)->set_target_claim_id(s->main_claim_id());
    End(s, debate::DuelState::NO_FURTHER_CHALLENGE, userId, now);
    return "";
}

// "47 hours", "3 hours 20 minutes", "12 minutes", "less than a minute".
inline std::string TimeLeft(int64_t seconds) {
    if (seconds < 60) return "less than a minute";
    const int64_t hours = seconds / 3600;
    const int64_t minutes = (seconds % 3600) / 60;
    const auto n = [](int64_t count, const std::string& unit) {
        return std::to_string(count) + " " + unit + (count == 1 ? "" : "s");
    };
    if (hours >= 12 || (hours > 0 && minutes == 0)) return n(hours, "hour");
    if (hours > 0) return n(hours, "hour") + " " + n(minutes, "minute");
    return n(minutes, "minute");
}

// The one sentence saying how it ended. Never who was right.
inline std::string EndingLine(const debate::DuelState& s, const std::string& endedBy) {
    switch (s.ending()) {
        case debate::DuelState::MAIN_CLAIM_CONCEDED:
            return endedBy + " conceded the main claim.";
        case debate::DuelState::NO_FURTHER_CHALLENGE:
            return endedBy + " has no further challenge.";
        case debate::DuelState::DID_NOT_ANSWER:
            return endedBy + " didn't answer in time.";
        default:
            return "";
    }
}

}  // namespace duel
