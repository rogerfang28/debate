#pragma once
// The rules of a 1v1 match (debate.DuelState), and nothing else: no database,
// no page, no clock of its own -- every function is told what time it is.
//
//   * The defender holds the main claim. The attacker takes the first turn.
//   * A turn is several moves made on the ordinary debate page: challenge an
//     opponent's claim, challenge its step ("doesn't follow"), add a reason
//     under one of your own claims, concede a challenge against you, give up
//     one of your own claims, or agree that one of the opponent's is true. A
//     challenge or reason is written as an ordinary claim at once, but only
//     its writer sees it until the turn ends (DuelDraftMove.claim_id); the
//     rest are kept in the turn. Then all of it is published at once, and the
//     other player's turn starts.
//   * Giving up a part never ends the match: only the main claim does. Agreeing
//     that a challenge is true doesn't answer it: its step may still be
//     challenged ("true, but it doesn't follow").
//   * You owe an answer to every challenge against you that is still standing
//     and that you haven't answered: challenge it back, challenge its step, or
//     concede it. You can't end your turn while you owe one. When the other
//     player challenges your answer, that is a new one you owe.
//   * At most ChallengeCap() challenges a turn that aren't answers to
//     something you owe, so nobody can bury the other player.
//   * Whoever is taking their turn has TurnSeconds() to end it. Running out
//     of time ends the match as "didn't answer" (or, by the settings, passes
//     the turn), drops the turn's moves, and says nothing about who was
//     right; it is never recorded as a concession.
//   * The match ends when the defender concedes the main claim (at once, not
//     at the end of the turn), either player concedes the debate, the
//     attacker has no further challenge, somebody didn't answer, or the turn
//     limit is reached (no winner named).
//   * The creator picks the settings (DuelSettings) before anybody accepts;
//     every default is the rule above.
//
// What stands is worked out from the published turns alone. A claim is out of
// the argument once it is given up, once its step is given up, or once
// anything it hangs from is. Matches from before turns held several moves
// read the same way: each old move was a turn of its own.
//
// Ordinary debates have no DuelState and never come here.

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "debate.pb.h"

namespace duel {

constexpr int64_t kAnswerSeconds = 48 * 60 * 60;
constexpr int kNewChallengesPerTurn = 3;
constexpr size_t kMaxClaim = 500;
constexpr size_t kMaxText = 4000;
constexpr size_t kMaxUrl = 2048;

using Kind = debate::DuelTurn::Kind;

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

// Which page a press comes from: anything published or drafted since moves it.
inline int Version(const debate::DuelState& s) { return s.turns_size() + s.draft_edits(); }

inline bool IsChallenge(Kind k) {
    return k == debate::DuelTurn::CHALLENGE_CLAIM || k == debate::DuelTurn::CHALLENGE_STEP;
}

// A move that writes a claim (and so has words), not one about a claim.
inline bool Writes(Kind k) { return IsChallenge(k) || k == debate::DuelTurn::SUPPORT; }

// ---------------------------------------------------------------------------
// The settings (zero is always the default)
// ---------------------------------------------------------------------------

// Seconds per turn; 0 for no limit.
inline int64_t TurnSeconds(const debate::DuelState& s) {
    const int64_t t = s.settings().turn_seconds();
    if (t < 0) return 0;
    return t > 0 ? t : AnswerSeconds();
}
// New challenges a turn; 0 for no limit.
inline int ChallengeCap(const debate::DuelState& s) {
    const int c = s.settings().challenges_per_turn();
    if (c < 0) return 0;
    return c > 0 ? c : kNewChallengesPerTurn;
}
inline bool MustAnswer(const debate::DuelState& s) { return !s.settings().answers_optional(); }

// The settings as the page offers them: each choice's words and its value.
// The first value of each list is never a default unless it says so.
struct Choice {
    const char* words;
    int64_t value;
};
inline const std::vector<Choice>& TimeChoices() {
    static const std::vector<Choice> c{{"10 minutes", 10 * 60},   {"1 hour", 60 * 60},
                                       {"24 hours", 24 * 60 * 60}, {"48 hours", 0},
                                       {"7 days", 7 * 24 * 60 * 60}, {"No limit", -1}};
    return c;
}
inline const std::vector<Choice>& TimeoutChoices() {
    static const std::vector<Choice> c{{"They lose the match", 0}, {"The turn passes to the other player", 1}};
    return c;
}
inline const std::vector<Choice>& AnswerChoices() {
    static const std::vector<Choice> c{{"Yes", 0}, {"No (it stays marked unanswered)", 1}};
    return c;
}
inline const std::vector<Choice>& CapChoices() {
    static const std::vector<Choice> c{{"1", 1}, {"3", 0}, {"5", 5}, {"No limit", -1}};
    return c;
}
inline const std::vector<Choice>& LimitChoices() {
    static const std::vector<Choice> c{{"No limit", 0}, {"10 turns", 10}, {"20 turns", 20}};
    return c;
}
inline const std::vector<Choice>& FirstChoices() {
    static const std::vector<Choice> c{{"The attacker", 0}, {"The defender", 1}};
    return c;
}
// The value of the choice with these words (the default if none has them).
inline int64_t ChoiceValue(const std::vector<Choice>& choices, const std::string& words) {
    for (const auto& c : choices) {
        if (words == c.words) return c.value;
    }
    return 0;
}
inline std::string ChoiceWords(const std::vector<Choice>& choices, int64_t value) {
    for (const auto& c : choices) {
        if (c.value == value) return c.words;
    }
    return "";
}

// The choices the page offers, and nothing else.
inline std::string SettingsProblem(const debate::DuelSettings& x) {
    static const std::set<int64_t> times{0, 10 * 60, 60 * 60, 24 * 60 * 60, 7 * 24 * 60 * 60, -1};
    static const std::set<int> caps{0, 1, 5, -1};
    static const std::set<int> limits{0, 10, 20};
    if (!times.count(x.turn_seconds()) || !caps.count(x.challenges_per_turn()) || !limits.count(x.turn_limit())) {
        return "Pick one of the choices offered.";
    }
    return "";
}

// The New debate page's presets: shortcuts that fill in the six settings
// above, nothing of their own. "standard" (and anything unknown) is every
// default.
inline debate::DuelSettings Preset(const std::string& name) {
    debate::DuelSettings x;
    if (name == "quick") {
        x.set_turn_seconds(10 * 60);
        x.set_turn_limit(10);
    } else if (name == "relaxed") {
        x.set_turn_seconds(-1);
        x.set_timeout_passes(true);
        x.set_answers_optional(true);
        x.set_challenges_per_turn(-1);
    }
    return x;
}
inline bool SameSettings(const debate::DuelSettings& a, const debate::DuelSettings& b) {
    return a.turn_seconds() == b.turn_seconds() && a.timeout_passes() == b.timeout_passes() &&
           a.answers_optional() == b.answers_optional() && a.challenges_per_turn() == b.challenges_per_turn() &&
           a.turn_limit() == b.turn_limit() && a.defender_first() == b.defender_first();
}

// ---------------------------------------------------------------------------
// What stands
// ---------------------------------------------------------------------------

// The argument as published (or, for a draft, as it would be): who said each
// claim, what it hangs from, and what has been given up.
struct Board {
    int main = 0;
    std::map<int, int> owner;      // claim -> who said it
    std::map<int, int> parent;     // challenge or reason -> the claim it is on
    std::map<int, Kind> kind;      // challenge or reason -> CHALLENGE_* | SUPPORT
    std::map<int, int> relation;   // challenge or reason -> its relation
    std::set<int> given;           // claims given up
    std::set<int> stepGiven;       // claims whose step was given up
    std::map<int, std::set<int>> agreedBy;  // claim -> the opponents who agreed it is true
    std::vector<int> order;        // challenges and reasons, as they came

    bool Has(int claim) const { return owner.count(claim) > 0; }
    int OwnerOf(int claim) const {
        const auto it = owner.find(claim);
        return it == owner.end() ? 0 : it->second;
    }
    int ParentOf(int claim) const {
        const auto it = parent.find(claim);
        return it == parent.end() ? 0 : it->second;
    }
    bool IsChallengeClaim(int claim) const {
        const auto it = kind.find(claim);
        return it != kind.end() && IsChallenge(it->second);
    }
    // Still part of the argument: not given up, its step not given up, and
    // the same for everything it hangs from.
    bool Alive(int claim) const {
        for (int c = claim, guard = 0; guard < 100000; ++guard) {
            if (!Has(c) || given.count(c) > 0 || stepGiven.count(c) > 0) return false;
            if (c == main) return true;
            c = ParentOf(c);
        }
        return false;
    }
    void Add(int claim, int by, Kind k, int on, int rel) {
        owner[claim] = by;
        parent[claim] = on;
        kind[claim] = k;
        relation[claim] = rel;
        order.push_back(claim);
    }
    bool Agreed(int claim, int by) const {
        const auto it = agreedBy.find(claim);
        return it != agreedBy.end() && it->second.count(by) > 0;
    }
    // `by` agrees `claim` is true: their own challenges of the claim itself
    // are withdrawn (a challenge of its step still stands).
    void Agree(int claim, int by) {
        agreedBy[claim].insert(by);
        for (const int x : order) {
            if (ParentOf(x) == claim && OwnerOf(x) == by && kind[x] == debate::DuelTurn::CHALLENGE_CLAIM) given.insert(x);
        }
    }
    // Giving way to challenge `c`: its claim, or (a step challenge) the step
    // of the claim it is on, is given up.
    void GiveWayTo(int c) {
        const int on = ParentOf(c);
        if (kind[c] == debate::DuelTurn::CHALLENGE_STEP) stepGiven.insert(on);
        else given.insert(on);
    }
};

inline Board Read(const debate::DuelState& s) {
    Board b;
    b.main = s.main_claim_id();
    b.owner[b.main] = s.defender_id();
    for (const auto& t : s.turns()) {
        switch (t.kind()) {
            case debate::DuelTurn::CHALLENGE_CLAIM:
            case debate::DuelTurn::CHALLENGE_STEP:
            case debate::DuelTurn::SUPPORT:
                if (t.claim_id() > 0) b.Add(t.claim_id(), t.actor_id(), t.kind(), t.target_claim_id(), t.relation_id());
                break;
            case debate::DuelTurn::CONCEDE:
                // target_claim_id is what was given up; on_step, only its step.
                if (t.on_step()) b.stepGiven.insert(t.target_claim_id());
                else b.given.insert(t.target_claim_id());
                break;
            case debate::DuelTurn::GIVE_UP:
                b.given.insert(t.claim_id());
                break;
            case debate::DuelTurn::AGREE:
                b.Agree(t.claim_id(), t.actor_id());
                break;
            case debate::DuelTurn::CONCEDE_DEBATE:
                if (t.actor_id() == s.defender_id()) b.given.insert(b.main);
                break;
            default:
                break;
        }
    }
    return b;
}

// Whether `player` has answered challenge `c` with a challenge that stands.
inline bool Answered(const Board& b, int c, int player) {
    for (const int x : b.order) {
        if (b.ParentOf(x) == c && b.OwnerOf(x) == player && b.IsChallengeClaim(x) && b.Alive(x)) return true;
    }
    return false;
}

// The challenges `player` still owes an answer to, oldest first.
inline std::vector<int> Owed(const Board& b, int player) {
    std::vector<int> out;
    for (const int c : b.order) {
        if (b.IsChallengeClaim(c) && b.OwnerOf(c) != player && b.OwnerOf(b.ParentOf(c)) == player && b.Alive(c) &&
            !Answered(b, c, player)) {
            out.push_back(c);
        }
    }
    return out;
}

inline std::vector<int> Owed(const debate::DuelState& s, int player) { return Owed(Read(s), player); }

// ---------------------------------------------------------------------------
// The turn being written
// ---------------------------------------------------------------------------

// The order a draft is published in: concessions, give-ups and agreements
// first (so nothing else in the turn hangs from something the same turn gave
// up), then the rest as they were written.
inline std::vector<int> PublishOrder(const debate::DuelState& s) {
    std::vector<int> out;
    for (int i = 0; i < s.draft_size(); ++i) {
        if (!Writes(s.draft(i).kind())) out.push_back(i);
    }
    for (int i = 0; i < s.draft_size(); ++i) {
        if (Writes(s.draft(i).kind())) out.push_back(i);
    }
    return out;
}

// A drafted claim stands on the board under the id it was written with
// (negative, for a move written without one: the rules on their own).
inline int DraftClaimId(const debate::DuelDraftMove& m) { return m.claim_id() > 0 ? m.claim_id() : -m.id(); }

// Claims the turn being written has made, which only their writer may see.
inline std::set<int> DraftClaims(const debate::DuelState& s) {
    std::set<int> out;
    for (const auto& m : s.draft()) {
        if (m.claim_id() > 0) out.insert(m.claim_id());
    }
    return out;
}

// Claims `viewerId` must not see: anything never sent, and the turn being
// written unless it is theirs.
inline std::set<int> HiddenFrom(const debate::DuelState& s, int viewerId) {
    std::set<int> out(s.unsent_claim_ids().begin(), s.unsent_claim_ids().end());
    if (viewerId <= 0 || viewerId != s.turn_user_id() || s.phase() != debate::DuelState::ACTIVE) {
        for (const int id : DraftClaims(s)) out.insert(id);
    }
    return out;
}

// Drops the turn being written: whatever it wrote is never sent.
inline void DropDraft(debate::DuelState* s) {
    for (const int id : DraftClaims(*s)) s->add_unsent_claim_ids(id);
    s->clear_draft();
}

// Why `m` can't be part of `player`'s turn on board `b` (which already has
// the turn's earlier moves on it), or "".
inline std::string MoveProblem(const Board& b, int player, const debate::DuelDraftMove& m) {
    const int t = m.target_claim_id();
    if (Writes(m.kind())) {
        const auto blank = m.claim().find_first_not_of(" \t\r\n") == std::string::npos;
        if (blank) return m.kind() == debate::DuelTurn::SUPPORT ? "Write your reason first." : "Write your challenge first.";
        if (m.claim().size() > kMaxClaim || m.description().size() > kMaxText ||
            m.source_excerpt().size() > kMaxText || m.source_url().size() > kMaxUrl) {
            return "That is too long. Keep it to a sentence or two and put the rest in the explanation.";
        }
    }
    if (t <= 0 || !b.Has(t)) return "That claim isn't in this match.";
    switch (m.kind()) {
        case debate::DuelTurn::CHALLENGE_CLAIM:
        case debate::DuelTurn::CHALLENGE_STEP:
            if (b.OwnerOf(t) == player) return "That's your own claim. Challenge your opponent's claims.";
            if (!b.Alive(t)) return "That point has been given up, so there is nothing left to challenge.";
            if (m.kind() == debate::DuelTurn::CHALLENGE_CLAIM && b.Agreed(t, player)) {
                return "You agreed that's true. You can still say it doesn't follow.";
            }
            if (m.kind() == debate::DuelTurn::CHALLENGE_STEP && t == b.main) {
                return "The main claim isn't an argument for anything, so challenge the claim.";
            }
            return "";
        case debate::DuelTurn::SUPPORT:
            if (b.OwnerOf(t) != player) return "You can add reasons only under your own claims.";
            if (!b.Alive(t)) return "That point has been given up.";
            return "";
        case debate::DuelTurn::CONCEDE:
            if (!b.IsChallengeClaim(t) || b.OwnerOf(t) == player) return "You can concede only a challenge against you.";
            if (!b.Alive(t)) return "That challenge no longer stands.";
            if (b.ParentOf(t) == b.main && b.kind.at(t) == debate::DuelTurn::CHALLENGE_CLAIM) {
                return "Conceding this gives up the main claim. Use \"Concede the main claim\".";
            }
            return "";
        case debate::DuelTurn::GIVE_UP:
            if (t == b.main) return "Giving up the main claim gives up the match. Use \"Concede debate\".";
            if (b.OwnerOf(t) != player) return "You can give up only your own claims.";
            if (!b.Alive(t)) return "That point has already been given up.";
            return "";
        case debate::DuelTurn::AGREE:
            if (t == b.main) return "Agreeing with the main claim gives up the match. Use \"Concede debate\".";
            if (b.OwnerOf(t) == player) return "That's your own claim.";
            if (!b.Alive(t)) return "That point has been given up.";
            if (b.Agreed(t, player)) return "You've already agreed with that.";
            return "";
        default:
            return "That isn't a move.";
    }
}

// Every move in `player`'s draft with a problem, by draft id; `out` is the
// board with the rest published. A move with a problem is left off the board,
// and the ones after it are checked without it.
// A challenge is an answer (free) when what it challenges is owed at that
// point in the turn: against the player, standing, and not yet answered --
// including one that came back because the turn gave up its earlier answer.
// Anything else is new, and counts.
inline std::map<int, std::string> Problems(const debate::DuelState& s, int player, Board* out = nullptr,
                                           int* newChallenges = nullptr) {
    Board b = Read(s);
    const int cap = ChallengeCap(s);
    int fresh = 0;
    std::map<int, std::string> problems;
    for (const int i : PublishOrder(s)) {
        const auto& m = s.draft(i);
        std::string problem = MoveProblem(b, player, m);
        if (problem.empty() && IsChallenge(m.kind())) {
            const int t = m.target_claim_id();
            const bool answer = b.IsChallengeClaim(t) && b.OwnerOf(b.ParentOf(t)) == player && !Answered(b, t, player);
            if (answer) {
                // free
            } else if (++fresh > cap && cap > 0) {
                problem = "You can make " + (cap == 1 ? std::string("1 new challenge") : std::to_string(cap) + " new challenges") +
                          " a turn. Answers to challenges against you don't count.";
            }
        }
        if (!problem.empty()) {
            problems[m.id()] = problem;
            continue;
        }
        if (m.kind() == debate::DuelTurn::CONCEDE) {
            b.GiveWayTo(m.target_claim_id());
        } else if (m.kind() == debate::DuelTurn::GIVE_UP) {
            b.given.insert(m.target_claim_id());
        } else if (m.kind() == debate::DuelTurn::AGREE) {
            b.Agree(m.target_claim_id(), player);
        } else {
            b.Add(DraftClaimId(m), player, m.kind(), m.target_claim_id(), m.relation_id());
        }
    }
    if (out != nullptr) *out = b;
    if (newChallenges != nullptr) *newChallenges = cap > 0 ? std::min(fresh, cap) : fresh;
    return problems;
}

// The board with the whole draft published, and the first problem in it in
// publishing order ("" if none).
inline std::string Simulate(const debate::DuelState& s, int player, Board* out) {
    const std::map<int, std::string> problems = Problems(s, player, out);
    for (const int i : PublishOrder(s)) {
        const auto it = problems.find(s.draft(i).id());
        if (it != problems.end()) return it->second;
    }
    return "";
}

// How many new challenges (not answers to something owed) the draft has.
inline int NewChallengesDrafted(const debate::DuelState& s, int player) {
    int fresh = 0;
    Problems(s, player, nullptr, &fresh);
    return fresh;
}

// ---------------------------------------------------------------------------
// The clock and the turn
// ---------------------------------------------------------------------------

inline debate::DuelTurn* AddTurn(debate::DuelState* s, int actorId, Kind kind, int64_t now) {
    debate::DuelTurn* t = s->add_turns();
    t->set_actor_id(actorId);
    t->set_kind(kind);
    t->set_at(now);
    t->set_turn_number(s->turn_number() + 1);
    return t;
}

inline void PassTo(debate::DuelState* s, int userId, int64_t now) {
    s->set_turn_user_id(userId);
    const int64_t seconds = TurnSeconds(*s);
    s->set_deadline(seconds > 0 ? now + seconds : 0);
}

inline bool TurnLimitReached(const debate::DuelState& s) {
    return s.settings().turn_limit() > 0 && s.turn_number() >= s.settings().turn_limit();
}

inline void End(debate::DuelState* s, debate::DuelState::Ending ending, int byUserId, int64_t at) {
    s->set_phase(debate::DuelState::OVER);
    s->set_ending(ending);
    s->set_ended_by(byUserId);
    s->set_ended_at(at);
    s->set_turn_user_id(0);
    s->set_deadline(0);
    s->set_open_claim_id(0);
    DropDraft(s);
}

// Applies the clock: whoever is taking their turn and has run out of time
// either loses the match ("didn't answer") or, by the settings, has the turn
// passed on (once: the next player's time starts from now, so nobody loses a
// turn nobody told them about). True if it changed anything. The draft goes
// with it, unpublished. Call before reading or changing a match: the clock
// does not need anybody to have had the page open.
inline bool Settle(debate::DuelState* s, int64_t now) {
    if (s->phase() != debate::DuelState::ACTIVE || s->deadline() <= 0 || now < s->deadline()) return false;
    const int late = s->turn_user_id();
    const int64_t at = s->deadline();
    if (!s->settings().timeout_passes()) {
        AddTurn(s, late, debate::DuelTurn::NO_ANSWER, at);
        End(s, debate::DuelState::DID_NOT_ANSWER, late, at);
        return true;
    }
    AddTurn(s, late, debate::DuelTurn::TIMED_OUT, at);
    DropDraft(s);
    s->set_turn_number(s->turn_number() + 1);
    if (TurnLimitReached(*s)) {
        End(s, debate::DuelState::TURN_LIMIT, 0, at);
        return true;
    }
    PassTo(s, OpponentOf(*s, late), now);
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
    PassTo(s, s->settings().defender_first() ? s->defender_id() : userId, now);
    return "";
}

// The creator's choice of rules, while nobody has accepted.
inline std::string SetSettings(debate::DuelState* s, int userId, const debate::DuelSettings& x) {
    if (userId <= 0 || userId != s->defender_id()) return "Only the person who made the match can change its settings.";
    if (s->phase() != debate::DuelState::WAITING) return "The settings are fixed once someone has accepted.";
    const std::string problem = SettingsProblem(x);
    if (!problem.empty()) return problem;
    *s->mutable_settings() = x;
    return "";
}

// Whether `userId` may do anything at all right now.
inline std::string TurnProblem(const debate::DuelState& s, int userId, int64_t now) {
    if (!IsPlayer(s, userId)) return "Only the two players can move in this match.";
    if (s.phase() == debate::DuelState::WAITING) return "The match starts when your opponent joins.";
    if (s.phase() != debate::DuelState::ACTIVE) return "This match is over.";
    if (s.deadline() > 0 && now >= s.deadline()) return "The time to answer has run out.";
    if (userId != s.turn_user_id()) return "It isn't your turn.";
    return "";
}

inline debate::DuelDraftMove* FindDraft(debate::DuelState* s, int draftId) {
    for (auto& m : *s->mutable_draft()) {
        if (m.id() == draftId) return &m;
    }
    return nullptr;
}

// Adds `m` to the turn (or, if `m.id()` names a move already in it, rewrites
// that one). Only CHALLENGE_CLAIM, CHALLENGE_STEP, SUPPORT and CONCEDE.
inline std::string Draft(debate::DuelState* s, int userId, debate::DuelDraftMove m, int64_t now) {
    const std::string turn = TurnProblem(*s, userId, now);
    if (!turn.empty()) return turn;
    debate::DuelState next = *s;
    if (m.id() > 0) {
        debate::DuelDraftMove* old = FindDraft(&next, m.id());
        if (old == nullptr) return "That move isn't in your turn any more.";
        *old = m;
    } else {
        // Conceding, giving up or agreeing with the same thing twice says
        // nothing new.
        if (!Writes(m.kind())) {
            for (const auto& d : s->draft()) {
                if (d.kind() == m.kind() && d.target_claim_id() == m.target_claim_id()) {
                    return m.kind() == debate::DuelTurn::CONCEDE ? "You've already conceded that this turn."
                           : m.kind() == debate::DuelTurn::GIVE_UP ? "You've already given that up this turn."
                                                                   : "You've already agreed with that this turn.";
                }
            }
        }
        m.set_id(s->next_draft_id() + 1);
        next.set_next_draft_id(m.id());
        *next.add_draft() = m;
    }
    // Only this move's own problem stops it: one the turn had already (say, a
    // move under something conceded since) is shown on that move instead.
    const std::map<int, std::string> problems = Problems(next, userId);
    const auto mine = problems.find(m.id());
    if (mine != problems.end()) return mine->second;
    next.set_draft_edits(s->draft_edits() + 1);
    *s = next;
    return "";
}

inline std::string Undraft(debate::DuelState* s, int userId, int draftId, int64_t now) {
    const std::string turn = TurnProblem(*s, userId, now);
    if (!turn.empty()) return turn;
    auto* draft = s->mutable_draft();
    for (int i = 0; i < draft->size(); ++i) {
        if (draft->Get(i).id() == draftId) {
            draft->DeleteSubrange(i, 1);
            s->set_draft_edits(s->draft_edits() + 1);
            return "";
        }
    }
    return "That move isn't in your turn any more.";
}

// "1 challenge", "2 challenges".
inline std::string Challenges(int n) { return std::to_string(n) + (n == 1 ? " challenge" : " challenges"); }

inline std::string EndTurnProblem(const debate::DuelState& s, int userId, int64_t now) {
    const std::string turn = TurnProblem(s, userId, now);
    if (!turn.empty()) return turn;
    Board after;
    const std::string problem = Simulate(s, userId, &after);
    if (!problem.empty()) return problem;
    const size_t owed = MustAnswer(s) ? Owed(after, userId).size() : 0;
    if (owed > 0) {
        return "Answer the " + Challenges(static_cast<int>(owed)) + " still open against you first.";
    }
    if (s.draft_size() == 0 && userId == s.attacker_id()) {
        return "Make a challenge first, or say you have no further challenge.";
    }
    return "";
}

// One move of the turn, as published: `claimId` and `relationId` are the ones
// the database gave it (CONCEDE needs neither). Call in PublishOrder.
inline void Record(debate::DuelState* s, int userId, const debate::DuelDraftMove& m, int claimId, int relationId,
                   int64_t now) {
    if (m.kind() == debate::DuelTurn::GIVE_UP || m.kind() == debate::DuelTurn::AGREE) {
        const Board b = Read(*s);
        const int c = m.target_claim_id();
        debate::DuelTurn* t = AddTurn(s, userId, m.kind(), now);
        t->set_claim_id(c);
        t->set_target_claim_id(c);
        const auto rel = b.relation.find(c);
        t->set_relation_id(rel == b.relation.end() ? 0 : rel->second);
        return;
    }
    if (m.kind() == debate::DuelTurn::CONCEDE) {
        const Board b = Read(*s);
        const int c = m.target_claim_id();
        debate::DuelTurn* t = AddTurn(s, userId, debate::DuelTurn::CONCEDE, now);
        t->set_claim_id(c);
        const auto rel = b.relation.find(c);
        t->set_relation_id(rel == b.relation.end() ? 0 : rel->second);
        t->set_target_claim_id(b.ParentOf(c));
        t->set_on_step(b.kind.count(c) > 0 && b.kind.at(c) == debate::DuelTurn::CHALLENGE_STEP);
        return;
    }
    debate::DuelTurn* t = AddTurn(s, userId, m.kind(), now);
    t->set_claim_id(claimId);
    t->set_relation_id(relationId);
    t->set_target_claim_id(m.target_claim_id());
}

// After the turn's moves are recorded: hands the turn over.
inline void FinishTurn(debate::DuelState* s, int userId, int64_t now) {
    const bool any = s->turns_size() > 0 && s->turns(s->turns_size() - 1).turn_number() == s->turn_number() + 1;
    if (!any) AddTurn(s, userId, debate::DuelTurn::PASS, now);
    s->clear_draft();
    s->set_turn_number(s->turn_number() + 1);
    if (TurnLimitReached(*s)) {
        End(s, debate::DuelState::TURN_LIMIT, 0, now);
        return;
    }
    PassTo(s, OpponentOf(*s, userId), now);
}

// For the rules on their own (tests): EndTurnProblem, then each move recorded
// with made-up ids (claim 100 + draft id, relation 1000 + that), then
// FinishTurn.
inline std::string EndTurnForTest(debate::DuelState* s, int userId, int64_t now, int idBase = 0) {
    const std::string problem = EndTurnProblem(*s, userId, now);
    if (!problem.empty()) return problem;
    const debate::DuelState before = *s;
    for (const int i : PublishOrder(before)) {
        const auto& m = before.draft(i);
        const int claim = idBase + 100 + m.id();
        Record(s, userId, m, claim, claim + 1000, now);
    }
    FinishTurn(s, userId, now);
    return "";
}

inline std::string ConcedeMainProblem(const debate::DuelState& s, int userId, int challengeId, int64_t now) {
    const std::string turn = TurnProblem(s, userId, now);
    if (!turn.empty()) return turn;
    if (userId != s.defender_id()) return "Only the defender holds the main claim.";
    const Board b = Read(s);
    if (!b.IsChallengeClaim(challengeId) || b.ParentOf(challengeId) != b.main ||
        b.kind.at(challengeId) != debate::DuelTurn::CHALLENGE_CLAIM || !b.Alive(challengeId)) {
        return "Pick the challenge to the main claim you are conceding to.";
    }
    return "";
}

// Gives up the main claim to challenge `challengeId`. Ends the match at once;
// whatever else was in the turn is dropped.
inline std::string ConcedeMain(debate::DuelState* s, int userId, int challengeId, int64_t now) {
    const std::string problem = ConcedeMainProblem(*s, userId, challengeId, now);
    if (!problem.empty()) return problem;
    DropDraft(s);
    debate::DuelDraftMove m;
    m.set_kind(debate::DuelTurn::CONCEDE);
    m.set_target_claim_id(challengeId);
    Record(s, userId, m, 0, 0, now);
    End(s, debate::DuelState::MAIN_CLAIM_CONCEDED, userId, now);
    return "";
}

// Either player, in their turn, gives up the whole match: for the defender
// that is giving up the main claim. Whatever else was in the turn is dropped.
inline std::string ConcedeDebate(debate::DuelState* s, int userId, int64_t now) {
    const std::string turn = TurnProblem(*s, userId, now);
    if (!turn.empty()) return turn;
    DropDraft(s);
    AddTurn(s, userId, debate::DuelTurn::CONCEDE_DEBATE, now)->set_target_claim_id(s->main_claim_id());
    End(s, userId == s->defender_id() ? debate::DuelState::MAIN_CLAIM_CONCEDED : debate::DuelState::DEBATE_CONCEDED,
        userId, now);
    return "";
}

// "I have no further challenge": the attacker, owing nothing once the turn's
// concessions are counted, and with no new challenge or reason drafted.
inline std::string StopProblem(const debate::DuelState& s, int userId, int64_t now) {
    const std::string turn = TurnProblem(s, userId, now);
    if (!turn.empty()) return turn;
    if (userId != s.attacker_id()) return "Only the attacker can end the match this way.";
    for (const auto& m : s.draft()) {
        if (Writes(m.kind())) {
            return "Take out the challenges and reasons in this turn first, or end your turn.";
        }
    }
    Board after;
    const std::string problem = Simulate(s, userId, &after);
    if (!problem.empty()) return problem;
    const size_t owed = MustAnswer(s) ? Owed(after, userId).size() : 0;
    if (owed > 0) return "Answer or concede the " + Challenges(static_cast<int>(owed)) + " still open against you first.";
    return "";
}

// After the turn's concessions are recorded (they are published with it).
inline void Stop(debate::DuelState* s, int userId, int64_t now) {
    AddTurn(s, userId, debate::DuelTurn::NO_MORE, now)->set_target_claim_id(s->main_claim_id());
    End(s, debate::DuelState::NO_FURTHER_CHALLENGE, userId, now);
}

// For the rules on their own (tests).
inline std::string StopForTest(debate::DuelState* s, int userId, int64_t now) {
    const std::string problem = StopProblem(*s, userId, now);
    if (!problem.empty()) return problem;
    const debate::DuelState before = *s;
    for (const int i : PublishOrder(before)) Record(s, userId, before.draft(i), 0, 0, now);
    Stop(s, userId, now);
    return "";
}

// ---------------------------------------------------------------------------
// Words
// ---------------------------------------------------------------------------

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
        case debate::DuelState::DEBATE_CONCEDED:
            return endedBy + " conceded the debate.";
        case debate::DuelState::TURN_LIMIT:
            return "The match reached its limit of " + std::to_string(s.settings().turn_limit()) + " turns.";
        default:
            return "";
    }
}

// ---------------------------------------------------------------------------
// The one-move page (replaced by the board)
// ---------------------------------------------------------------------------

inline const debate::DuelTurn* ChallengeBy(const debate::DuelState& s, int claimId) {
    if (claimId <= 0) return nullptr;
    for (const auto& t : s.turns()) {
        if (IsChallenge(t.kind()) && t.claim_id() == claimId) return &t;
    }
    return nullptr;
}

// The oldest challenge the player to move owes, as the one-move page shows it.
inline int FirstOwed(const debate::DuelState& s) {
    if (s.phase() != debate::DuelState::ACTIVE) return 0;
    const std::vector<int> owed = Owed(s, s.turn_user_id());
    return owed.empty() ? 0 : owed.front();
}

inline const debate::DuelTurn* OpenChallenge(const debate::DuelState& s) { return ChallengeBy(s, FirstOwed(s)); }

inline int AnswerTarget(const debate::DuelState& s) {
    const int owed = FirstOwed(s);
    return owed > 0 ? owed : s.main_claim_id();
}

}  // namespace duel
