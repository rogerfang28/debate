// test_duel.cc -- 1v1 matches.
//
//   DuelRules    utils/Duel.h on its own, with a clock we set: the lock, each
//                kind of answer, concessions at every depth, the deadline
//   DuelMatch    the same through the moderator, played with the ordinary
//                buttons as the site sends them: joining, unsent moves seen by
//                their writer alone, edit and take out, what isn't a move
//                refused, the clock, the page, and an ordinary debate left
//                exactly as it was

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <cstdlib>
#include <string>
#include <vector>

#include "client_message.pb.h"
#include "debate.pb.h"
#include "debate_event.pb.h"
#include "database/sqlite/Database.h"
#include "debateModerator/DebateModerator.h"
#include "utils/DebateWrapper.h"
#include "utils/Duel.h"
#include "virtualRenderer/ClientMessageHandler/DuelEventParser.h"
#include "database/virtualrenderer/VRUserDatabase.h"
#include "virtualRenderer/LayoutGenerator/LayoutGenerator.h"

#ifdef _WIN32
#include <process.h>
#define GETPID _getpid
#else
#include <unistd.h>
#define GETPID getpid
#endif

using debate::DuelState;
using debate::DuelTurn;

namespace {

constexpr int kDef = 1, kAtt = 2, kMain = 100;
constexpr int64_t kT0 = 1'000'000;
constexpr int64_t k48h = 48 * 60 * 60;

void setEnv(const char* name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name, value.c_str());
#else
    if (value.empty()) unsetenv(name); else setenv(name, value.c_str(), 1);
#endif
}

void removeDb(const std::string& path) {
    for (const char* tail : {"", "-wal", "-shm"}) std::remove((path + tail).c_str());
}

// A match that has just been joined: the attacker to move, nothing open.
DuelState started() {
    DuelState s = duel::Create(kDef, kMain, "code");
    EXPECT_EQ(duel::Join(&s, kAtt, "code", kT0), "");
    return s;
}

using K = debate::DuelTurn;

// A move added to the turn being written; "" if it was taken.
std::string draft(DuelState* s, int by, DuelTurn::Kind kind, int target, const std::string& words = "Because") {
    debate::DuelDraftMove m;
    m.set_kind(kind);
    m.set_target_claim_id(target);
    m.set_claim(words);
    return duel::Draft(s, by, m, kT0);
}

// The claim id the next draft move will be published under (EndTurnForTest
// numbers them 100 + draft id).
int nextClaim(const DuelState& s) { return 100 + s.next_draft_id() + 1; }

void endTurn(DuelState* s, int by) { ASSERT_EQ(duel::EndTurnForTest(s, by, kT0), ""); }

// One whole turn of challenges against `targets`; returns the new claims.
std::vector<int> challengeAll(DuelState* s, int by, const std::vector<int>& targets) {
    std::vector<int> made;
    for (const int t : targets) {
        made.push_back(nextClaim(*s));
        EXPECT_EQ(draft(s, by, K::CHALLENGE_CLAIM, t), "");
    }
    duel::EndTurnForTest(s, by, kT0);
    return made;
}

std::vector<int> owed(const DuelState& s, int who) { return duel::Owed(s, who); }

}  // namespace

// ===========================================================================
// The rules
// ===========================================================================

TEST(DuelRules, JoiningTakesTheCodeAndOnlyOneOpponent) {
    DuelState s = duel::Create(kDef, kMain, "code");
    EXPECT_FALSE(duel::Settle(&s, kT0 + 1000 * k48h));  // no clock while waiting
    EXPECT_NE(duel::Join(&s, kAtt, "wrong", kT0), "");
    EXPECT_NE(duel::Join(&s, kAtt, "", kT0), "");
    EXPECT_NE(duel::Join(&s, kDef, "code", kT0), "");
    EXPECT_EQ(s.phase(), DuelState::WAITING);
    EXPECT_EQ(duel::Join(&s, kAtt, "code", kT0), "");
    EXPECT_EQ(s.phase(), DuelState::ACTIVE);
    EXPECT_EQ(s.turn_user_id(), kAtt);
    EXPECT_EQ(s.deadline(), kT0 + k48h);
    EXPECT_NE(duel::Join(&s, 3, "code", kT0), "");
    EXPECT_EQ(s.attacker_id(), kAtt);
}

// The New debate page's presets only fill in choices the settings offer,
// and a match made with one starts with those rules.
TEST(DuelRules, PresetsAreChoicesOnOffer) {
    for (const char* name : {"quick", "standard", "relaxed", "anything"}) {
        EXPECT_EQ(duel::SettingsProblem(duel::Preset(name)), "") << name;
    }
    EXPECT_TRUE(duel::SameSettings(duel::Preset("standard"), debate::DuelSettings()));
    DuelState s = duel::Create(kDef, kMain, "code");
    EXPECT_EQ(duel::SetSettings(&s, kDef, duel::Preset("quick")), "");
    EXPECT_EQ(duel::TurnSeconds(s), 10 * 60);
    EXPECT_EQ(s.settings().turn_limit(), 10);
    EXPECT_EQ(duel::Join(&s, kAtt, "code", kT0), "");
    EXPECT_EQ(s.deadline(), kT0 + 10 * 60);
    EXPECT_NE(duel::SetSettings(&s, kDef, duel::Preset("relaxed")), "");  // locked once accepted
}

TEST(DuelRules, ATurnHoldsSeveralMovesAndNothingCountsUntilItEnds) {
    DuelState s = started();
    EXPECT_NE(draft(&s, kDef, K::CHALLENGE_CLAIM, kMain), "");  // the attacker goes first
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain, "Buses can't carry everyone"), "");
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain, "Deliveries need roads"), "");
    // Written, not published: nothing is owed yet and the turn hasn't moved.
    EXPECT_EQ(s.draft_size(), 2);
    EXPECT_EQ(s.turns_size(), 0);
    EXPECT_TRUE(owed(s, kDef).empty());
    EXPECT_EQ(s.turn_user_id(), kAtt);
    endTurn(&s, kAtt);
    EXPECT_EQ(s.draft_size(), 0);
    EXPECT_EQ(s.turns_size(), 2);
    EXPECT_EQ(s.turns(0).turn_number(), 1);
    EXPECT_EQ(s.turns(1).turn_number(), 1);
    EXPECT_EQ(s.turn_number(), 1);
    EXPECT_EQ(s.turn_user_id(), kDef);
    EXPECT_EQ(s.deadline(), kT0 + k48h);
    EXPECT_EQ(owed(s, kDef), (std::vector<int>{101, 102}));
    EXPECT_TRUE(owed(s, kAtt).empty());
}

TEST(DuelRules, YouCantEndYourTurnOwingAnAnswer) {
    DuelState s = started();
    const auto first = challengeAll(&s, kAtt, {kMain, kMain});
    EXPECT_EQ(duel::EndTurnProblem(s, kDef, kT0), "Answer the 2 challenges still open against you first.");
    EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_CLAIM, first[0]), "");
    EXPECT_EQ(duel::EndTurnProblem(s, kDef, kT0), "Answer the 1 challenge still open against you first.");
    // Conceding one against the main claim is giving up the main claim: not a
    // move in the turn but the end of the match.
    EXPECT_NE(draft(&s, kDef, K::CONCEDE, first[1]), "");
    EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_STEP, first[1]), "");
    endTurn(&s, kDef);
    // Both of the defender's answers are now owed by the attacker.
    EXPECT_EQ(owed(s, kAtt).size(), 2u);
    EXPECT_EQ(duel::StopProblem(s, kAtt, kT0), "Answer or concede the 2 challenges still open against you first.");
}

TEST(DuelRules, TheCapCountsOnlyNewChallenges) {
    DuelState s = started();
    for (int i = 0; i < duel::kNewChallengesPerTurn; ++i) EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain), "");
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain),
              "You can make 3 new challenges a turn. Answers to challenges against you don't count.");
    EXPECT_EQ(duel::NewChallengesDrafted(s, kAtt), 3);
    endTurn(&s, kAtt);
    // Three answers owed: none of them count, and three new ones still fit.
    for (const int c : owed(s, kDef)) EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_CLAIM, c), "");
    EXPECT_EQ(duel::NewChallengesDrafted(s, kDef), 0);
    endTurn(&s, kDef);
    const auto answers = owed(s, kAtt);
    ASSERT_EQ(answers.size(), 3u);
    for (const int c : answers) EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, c), "");
    for (int i = 0; i < 3; ++i) EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain), "");
    // A second answer to the same challenge is a new one.
    EXPECT_NE(draft(&s, kAtt, K::CHALLENGE_CLAIM, answers[0]), "");
    EXPECT_EQ(duel::EndTurnProblem(s, kAtt, kT0), "");
}

TEST(DuelRules, ConcedingInsideATurnPutsWhatItAnsweredBack) {
    DuelState s = started();
    const int c1 = challengeAll(&s, kAtt, {kMain})[0];
    const int c2 = challengeAll(&s, kDef, {c1})[0];
    const int c3 = challengeAll(&s, kAtt, {c2})[0];
    ASSERT_EQ(owed(s, kDef), (std::vector<int>{c3}));
    // The defender gives up their reply: the first challenge is owed again.
    EXPECT_EQ(draft(&s, kDef, K::CONCEDE, c3), "");
    EXPECT_EQ(duel::EndTurnProblem(s, kDef, kT0), "Answer the 1 challenge still open against you first.");
    // Nothing more can hang from what this turn gave up.
    EXPECT_EQ(draft(&s, kDef, K::SUPPORT, c2), "That point has been given up.");
    const int c4 = nextClaim(s);
    EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_CLAIM, c1, "Another way"), "");
    endTurn(&s, kDef);
    EXPECT_EQ(s.turns(3).kind(), K::CONCEDE);  // published first
    EXPECT_EQ(s.turns(3).target_claim_id(), c2);
    EXPECT_EQ(s.turns(3).claim_id(), c3);
    EXPECT_EQ(s.turns(3).relation_id(), c3 + 1000);
    EXPECT_EQ(owed(s, kAtt), (std::vector<int>{c4}));
    // The attacker gives up their first challenge itself: nothing is left.
    EXPECT_EQ(draft(&s, kAtt, K::CONCEDE, c4), "");
    endTurn(&s, kAtt);
    EXPECT_TRUE(owed(s, kDef).empty());
    EXPECT_TRUE(owed(s, kAtt).empty());
    EXPECT_EQ(s.phase(), DuelState::ACTIVE);
}

TEST(DuelRules, ConcedingAStepKeepsTheClaimButNotItsWeight) {
    DuelState s = started();
    const int c1 = challengeAll(&s, kAtt, {kMain})[0];
    EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_STEP, c1, "True, but it doesn't follow"), "");
    endTurn(&s, kDef);
    const int step = s.turns(1).claim_id();
    EXPECT_EQ(s.turns(1).kind(), K::CHALLENGE_STEP);
    EXPECT_EQ(draft(&s, kAtt, K::CONCEDE, step), "");
    endTurn(&s, kAtt);
    EXPECT_TRUE(s.turns(2).on_step());
    EXPECT_EQ(s.turns(2).target_claim_id(), c1);
    const duel::Board b = duel::Read(s);
    EXPECT_EQ(b.given.count(c1), 0u);
    EXPECT_FALSE(b.Alive(c1));
    EXPECT_TRUE(owed(s, kDef).empty());
}

TEST(DuelRules, ConcedingTheMainClaimEndsItAtOnce) {
    DuelState s = started();
    const auto cs = challengeAll(&s, kAtt, {kMain, kMain});
    EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_CLAIM, cs[0]), "");
    EXPECT_NE(duel::ConcedeMainProblem(s, kAtt, cs[1], kT0), "");
    EXPECT_NE(duel::ConcedeMainProblem(s, kDef, kMain, kT0), "");
    EXPECT_EQ(duel::ConcedeMain(&s, kDef, cs[1], kT0 + 5), "");
    EXPECT_EQ(s.phase(), DuelState::OVER);
    EXPECT_EQ(s.ending(), DuelState::MAIN_CLAIM_CONCEDED);
    EXPECT_EQ(s.ended_by(), kDef);
    EXPECT_EQ(s.draft_size(), 0);  // the rest of the turn is dropped
    EXPECT_EQ(s.turns(s.turns_size() - 1).kind(), K::CONCEDE);
    EXPECT_EQ(duel::EndingLine(s, "Dee"), "Dee conceded the main claim.");
    EXPECT_NE(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain), "");
    EXPECT_FALSE(duel::Settle(&s, kT0 + 10 * k48h));
}

TEST(DuelRules, MovesGoOnlyWhereTheyMakeSense) {
    DuelState s = started();
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_STEP, kMain), "The main claim isn't an argument for anything, so challenge the claim.");
    EXPECT_EQ(draft(&s, kAtt, K::SUPPORT, kMain), "You can add reasons only under your own claims.");
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, 999), "That claim isn't in this match.");
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain, "  "), "Write your challenge first.");
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain, std::string(501, 'x')),
              "That is too long. Keep it to a sentence or two and put the rest in the explanation.");
    EXPECT_EQ(draft(&s, kAtt, K::CONCEDE, kMain), "You can concede only a challenge against you.");
    const int c1 = challengeAll(&s, kAtt, {kMain})[0];
    EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_CLAIM, kMain), "That's your own claim. Challenge your opponent's claims.");
    EXPECT_EQ(draft(&s, kDef, K::SUPPORT, c1), "You can add reasons only under your own claims.");
    EXPECT_EQ(draft(&s, kDef, K::SUPPORT, kMain, "Most trips are short"), "");  // a reason is never owed
    EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_CLAIM, c1), "");
    endTurn(&s, kDef);
    EXPECT_EQ(s.turns(1).kind(), K::SUPPORT);
    EXPECT_EQ(owed(s, kAtt).size(), 1u);
    // The attacker may challenge the reason too; that one counts as new.
    const int reason = s.turns(1).claim_id();
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_STEP, reason), "");
    EXPECT_EQ(duel::NewChallengesDrafted(s, kAtt), 1);
}

TEST(DuelRules, AnEmptyTurnIsAPassOrTheEnd) {
    DuelState s = started();
    // The attacker with nothing to answer: make a challenge, or stop.
    EXPECT_EQ(duel::EndTurnProblem(s, kAtt, kT0), "Make a challenge first, or say you have no further challenge.");
    EXPECT_NE(duel::StopProblem(s, kDef, kT0), "");
    const int c1 = challengeAll(&s, kAtt, {kMain})[0];
    const int c2 = challengeAll(&s, kDef, {c1})[0];
    // Owing an answer, the attacker can't walk off -- unless the turn's
    // concessions settle it; then they are published with the ending.
    EXPECT_NE(duel::StopProblem(s, kAtt, kT0), "");
    EXPECT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain), "");
    EXPECT_EQ(draft(&s, kAtt, K::CONCEDE, c2), "");
    EXPECT_EQ(duel::StopProblem(s, kAtt, kT0), "Take out the challenges and reasons in this turn first, or end your turn.");
    DuelState stopped = s;
    ASSERT_EQ(duel::Undraft(&stopped, kAtt, stopped.draft(0).id(), kT0), "");
    EXPECT_EQ(duel::StopForTest(&stopped, kAtt, kT0), "");
    EXPECT_EQ(stopped.ending(), DuelState::NO_FURTHER_CHALLENGE);
    EXPECT_EQ(stopped.turns(stopped.turns_size() - 2).kind(), K::CONCEDE);
    EXPECT_EQ(duel::EndingLine(stopped, "Abe"), "Abe has no further challenge.");
    // Or the attacker only concedes and ends the turn: the defender owes
    // nothing, and may pass.
    ASSERT_EQ(duel::Undraft(&s, kAtt, s.draft(0).id(), kT0), "");
    endTurn(&s, kAtt);
    EXPECT_TRUE(owed(s, kDef).empty());
    EXPECT_EQ(duel::EndTurnProblem(s, kDef, kT0), "");
    endTurn(&s, kDef);
    EXPECT_EQ(s.turns(s.turns_size() - 1).kind(), K::PASS);
    EXPECT_EQ(s.turn_user_id(), kAtt);
}

TEST(DuelRules, TheDraftIsTheWritersToChange) {
    DuelState s = started();
    const int v0 = duel::Version(s);
    ASSERT_EQ(draft(&s, kAtt, K::CHALLENGE_CLAIM, kMain, "First words"), "");
    EXPECT_EQ(duel::Version(s), v0 + 1);
    debate::DuelDraftMove m = s.draft(0);
    m.set_claim("Better words");
    EXPECT_EQ(duel::Draft(&s, kAtt, m, kT0), "");
    EXPECT_EQ(s.draft_size(), 1);
    EXPECT_EQ(s.draft(0).claim(), "Better words");
    m.set_claim("");
    EXPECT_EQ(duel::Draft(&s, kAtt, m, kT0), "Write your challenge first.");
    EXPECT_EQ(s.draft(0).claim(), "Better words");
    EXPECT_NE(duel::Draft(&s, kDef, m, kT0), "");  // not their turn
    EXPECT_NE(duel::Undraft(&s, kDef, m.id(), kT0), "");
    EXPECT_EQ(duel::Undraft(&s, kAtt, m.id(), kT0), "");
    EXPECT_EQ(s.draft_size(), 0);
    EXPECT_NE(duel::Undraft(&s, kAtt, m.id(), kT0), "");
    EXPECT_EQ(duel::Version(s), v0 + 3);
}

TEST(DuelRules, TheClockRunsOutOnWhoeverIsTakingTheirTurn) {
    DuelState s = started();
    challengeAll(&s, kAtt, {kMain});
    ASSERT_EQ(draft(&s, kDef, K::SUPPORT, kMain), "");
    DuelState late = s;
    EXPECT_FALSE(duel::Settle(&s, kT0 + k48h - 1));
    EXPECT_TRUE(duel::Settle(&late, kT0 + k48h));
    EXPECT_EQ(late.phase(), DuelState::OVER);
    EXPECT_EQ(late.ending(), DuelState::DID_NOT_ANSWER);
    EXPECT_EQ(late.ended_by(), kDef);
    EXPECT_EQ(late.draft_size(), 0);  // never published
    EXPECT_EQ(late.turns(late.turns_size() - 1).kind(), K::NO_ANSWER);  // not a CONCEDE
    EXPECT_EQ(duel::EndingLine(late, "Dee"), "Dee didn't answer in time.");
    EXPECT_FALSE(duel::Settle(&late, kT0 + 2 * k48h));  // once
    // A late turn is refused even before anything has settled the match.
    EXPECT_NE(duel::EndTurnForTest(&s, kDef, kT0 + k48h), "");
    EXPECT_EQ(s.turns_size(), 1);
    // The attacker's first turn is on the clock too.
    DuelState silent = started();
    EXPECT_TRUE(duel::Settle(&silent, kT0 + k48h));
    EXPECT_EQ(silent.ended_by(), kAtt);
}

TEST(DuelRules, AMatchFromBeforeTurnsReadsTheSameWay) {
    // One move per turn, no turn numbers, the open challenge kept in
    // open_claim_id: as matches 100-102 were stored.
    DuelState s = started();
    auto add = [&](int by, DuelTurn::Kind kind, int claim, int target) {
        DuelTurn* t = s.add_turns();
        t->set_actor_id(by);
        t->set_kind(kind);
        t->set_claim_id(claim);
        t->set_relation_id(claim + 1000);
        t->set_target_claim_id(target);
    };
    add(kAtt, K::CHALLENGE_CLAIM, 101, kMain);
    add(kDef, K::CHALLENGE_CLAIM, 102, 101);
    add(kAtt, K::CHALLENGE_CLAIM, 103, 102);
    DuelTurn* gave = s.add_turns();  // the defender gave up 102
    gave->set_actor_id(kDef);
    gave->set_kind(K::CONCEDE);
    gave->set_relation_id(1103);
    gave->set_target_claim_id(102);
    s.set_open_claim_id(101);
    s.set_turn_user_id(kDef);
    EXPECT_EQ(owed(s, kDef), (std::vector<int>{101}));
    EXPECT_TRUE(owed(s, kAtt).empty());
    EXPECT_EQ(duel::FirstOwed(s), 101);
    EXPECT_EQ(draft(&s, kDef, K::CHALLENGE_CLAIM, 101), "");
    ASSERT_EQ(duel::EndTurnForTest(&s, kDef, kT0, /*idBase=*/100), "");  // ids 201, ...
    EXPECT_EQ(s.turn_user_id(), kAtt);
    EXPECT_EQ(owed(s, kAtt).size(), 1u);
}

TEST(DuelRules, SomebodyCanAlwaysEndTheirTurn) {
    // Every state reached by a few kinds of turn, eight turns deep: the player
    // to move can always end their turn somehow, and the other can do nothing.
    int seen = 0;
    auto walk = [&](auto&& self, const DuelState& s, int depth) -> void {
        ++seen;
        if (s.phase() == DuelState::OVER) {
            EXPECT_EQ(s.turn_user_id(), 0);
            return;
        }
        const int who = s.turn_user_id();
        const int other = duel::OpponentOf(s, who);
        ASSERT_TRUE(duel::IsPlayer(s, who));
        ASSERT_GT(s.deadline(), 0);
        {
            DuelState probe = s;
            ASSERT_NE(draft(&probe, other, K::CHALLENGE_CLAIM, kMain), "");
            ASSERT_NE(duel::EndTurnProblem(s, other, kT0), "");
        }
        const std::vector<int> due = owed(s, who);
        const duel::Board b = duel::Read(s);
        auto mainChallenge = [&](int c) { return b.ParentOf(c) == kMain && b.kind.at(c) == K::CHALLENGE_CLAIM; };
        std::vector<DuelState> next;
        // Answer everything with a challenge (and, for the attacker, one more).
        for (const bool extra : {false, true}) {
            DuelState n = s;
            for (const int c : due) ASSERT_EQ(draft(&n, who, K::CHALLENGE_CLAIM, c), "");
            if (!extra && who == kAtt && due.empty()) continue;  // an empty turn is a stop, below
            if (extra) {
                if (who != kAtt || !b.Alive(kMain)) continue;
                ASSERT_EQ(draft(&n, who, K::CHALLENGE_CLAIM, kMain), "");
            }
            ASSERT_EQ(duel::EndTurnProblem(n, who, kT0), "") << "answering everything";
            next.push_back(n);
        }
        // Concede what can be conceded, answer the rest.
        {
            DuelState n = s;
            for (const int c : due) {
                // One conceded point can take another owed one with it.
                draft(&n, who, mainChallenge(c) ? K::CHALLENGE_CLAIM : K::CONCEDE, c);
            }
            const std::string problem = duel::EndTurnProblem(n, who, kT0);
            // Giving up a reply can bring back what it answered: answer that too.
            if (problem.rfind("Answer the", 0) == 0) {
                duel::Board after;
                duel::Simulate(n, who, &after);
                for (const int c : duel::Owed(after, who)) ASSERT_EQ(draft(&n, who, K::CHALLENGE_CLAIM, c), "");
            } else if (problem == "Make a challenge first, or say you have no further challenge.") {
                ASSERT_EQ(duel::StopProblem(n, who, kT0), "");
            }
            if (duel::EndTurnProblem(n, who, kT0).empty()) next.push_back(n);
        }
        if (who == kAtt && due.empty()) {
            DuelState n = s;
            ASSERT_EQ(duel::StopForTest(&n, who, kT0), "");
            self(self, n, 0);
        }
        if (who == kDef && b.Alive(kMain)) {
            for (const int c : due) {
                if (!mainChallenge(c)) continue;
                DuelState n = s;
                ASSERT_EQ(duel::ConcedeMain(&n, who, c, kT0), "");
                self(self, n, 0);
                break;
            }
        }
        if (depth == 0) return;
        for (DuelState& n : next) {
            ASSERT_EQ(duel::EndTurnForTest(&n, who, kT0), "");
            self(self, n, depth - 1);
        }
    };
    walk(walk, started(), 8);
    EXPECT_GT(seen, 300);
}

TEST(DuelRules, TimeLeftReadsPlainly) {
    EXPECT_EQ(duel::TimeLeft(k48h), "48 hours");
    EXPECT_EQ(duel::TimeLeft(k48h - 1), "47 hours");
    EXPECT_EQ(duel::TimeLeft(3 * 3600 + 20 * 60), "3 hours 20 minutes");
    EXPECT_EQ(duel::TimeLeft(60), "1 minute");
    EXPECT_EQ(duel::TimeLeft(5), "less than a minute");
}

TEST(DuelEvents, ButtonsCarryTheVersionTheyWereDrawnFor) {
    client_message::ClientMessage m;
    auto put = [&](const std::string& id, const std::string& value) {
        auto* c = m.mutable_page_data()->add_components();
        c->set_id(id);
        c->set_value(value);
    };
    put("duelInvite", "abc");
    EXPECT_EQ(duel_events::Parse("duelJoin_7", "onClick", m).duel_action().invite_code(), "abc");
    const auto pick = duel_events::Parse("duelPick_stop_0_7_3", "onClick", m);
    EXPECT_EQ(pick.type(), debate_event::DUEL_PICK);
    EXPECT_EQ(pick.duel_action().option(), "stop");
    EXPECT_EQ(duel_events::Parse("duelPick_back_0_7_3", "onClick", m).duel_action().option(), "");
    const auto remove = duel_events::Parse("duelRemove_4_7_3", "onClick", m);
    EXPECT_EQ(remove.type(), debate_event::DUEL_UNDRAFT);
    EXPECT_EQ(remove.duel_action().draft_id(), 4);
    EXPECT_EQ(remove.duel_action().turn(), 3);
    const auto end = duel_events::Parse("duelEnd_7_3", "onClick", m);
    EXPECT_EQ(end.type(), debate_event::DUEL_END_TURN);
    EXPECT_EQ(end.duel_action().debate_id(), 7);
    EXPECT_EQ(duel_events::Parse("duelStop_7_3", "onClick", m).type(), debate_event::DUEL_STOP);
    // The match's old buttons of its own are gone: moves are the ordinary ones.
    EXPECT_EQ(duel_events::Parse("duelSave_step_12_7_3", "onClick", m).type(), debate_event::NONE);
    EXPECT_EQ(duel_events::Parse("duelSelect_7_12", "onClick", m).type(), debate_event::NONE);
    EXPECT_EQ(duel_events::Parse("duelConcede_12_7_3", "onClick", m).type(), debate_event::NONE);
    EXPECT_EQ(duel_events::Parse("duelSend_step_7_3", "onClick", m).type(), debate_event::NONE);
    // Concede debate, and the creator's settings as the page's choices.
    EXPECT_EQ(duel_events::Parse("duelConcede_7_3", "onClick", m).type(), debate_event::DUEL_CONCEDE);
    put("duelSetTime", "10 minutes");
    put("duelSetTimeout", "The turn passes to the other player");
    put("duelSetAnswers", "No (it stays marked unanswered)");
    put("duelSetCap", "No limit");
    put("duelSetLimit", "20 turns");
    put("duelSetFirst", "The defender");
    const auto set = duel_events::Parse("duelSettings_7", "onClick", m);
    EXPECT_EQ(set.type(), debate_event::DUEL_SETTINGS);
    EXPECT_EQ(set.duel_action().debate_id(), 7);
    EXPECT_EQ(set.duel_action().turn_seconds(), 600);
    EXPECT_TRUE(set.duel_action().timeout_passes());
    EXPECT_TRUE(set.duel_action().answers_optional());
    EXPECT_EQ(set.duel_action().challenges_per_turn(), -1);
    EXPECT_EQ(set.duel_action().turn_limit(), 20);
    EXPECT_TRUE(set.duel_action().defender_first());
}

// ===========================================================================
// Through the moderator, with the ordinary buttons
// ===========================================================================

class DuelMatch : public ::testing::Test {
protected:
    void SetUp() override {
        path_ = "test_duel_" + std::to_string(GETPID()) + ".sqlite3";
        removeDb(path_);
        setEnv("DB_PATH", path_);
        db_ = new Database(path_);
        moderator_ = new DebateModerator(*db_);
        dee_ = moderator_->createUserIfNotExist("dee");
        abe_ = moderator_->createUserIfNotExist("abe");
        eve_ = moderator_->createUserIfNotExist("eve");
        visitor_ = moderator_->createUserIfNotExist("visitor-0000abcd");
    }
    void TearDown() override {
        duel::RequestedInvite().clear();
        delete moderator_;
        delete db_;
        setEnv("DB_PATH", "");
        removeDb(path_);
    }

    DebateWrapper& wrap() { return moderator_->getDebateWrapper(); }
    debate_event::DebateEvent as(int userId, debate_event::EventType type) {
        debate_event::DebateEvent e;
        e.mutable_user()->set_user_id(userId);
        e.mutable_user()->set_username(wrap().getUserProtobuf(userId).username());
        e.mutable_user()->set_is_logged_in(true);
        e.set_type(type);
        return e;
    }
    moderator_to_vr::ModeratorToVRMessage send(debate_event::DebateEvent e) { return moderator_->handleRequest(e); }
    debate::Debate debateOf(int id) {
        debate::Debate d;
        const auto bytes = wrap().getDebateProtobuf(id);
        if (!bytes.empty()) d.ParseFromArray(bytes.data(), static_cast<int>(bytes.size()));
        return d;
    }
    // Is the visitor being asked to sign in, or is a press waiting for it?
    bool asked() {
        const auto v = wrap().getUserProtobuf(visitor_);
        return v.sign_in_open() || !v.pending_action().empty();
    }
    DuelState state() { return debateOf(id_).duel(); }
    std::string notice(int userId) {
        return wrap().getUserProtobuf(userId).engagement().debating_info().duel_notice();
    }
    int selected(int userId) { return wrap().getUserProtobuf(userId).engagement().debating_info().current_claim().id(); }
    std::vector<debate::MoveType> moves(int debateId) {
        std::vector<debate::MoveType> out;
        for (const auto& m : wrap().getMovesForDebate(debateId)) out.push_back(m.type());
        return out;
    }

    void create() {
        auto e = as(dee_, debate_event::CREATE_DEBATE);
        e.mutable_create_debate()->set_debate_topic("Cities should ban cars");
        e.mutable_create_debate()->set_one_on_one(true);
        send(e);
        id_ = wrap().getUserDebateIds(dee_).back();
    }
    void enter(int userId, int debateId) {
        auto e = as(userId, debate_event::ENTER_DEBATE);
        e.mutable_enter_debate()->set_debate_id(debateId);
        send(e);
    }
    void join(int userId, const std::string& code) {
        auto e = as(userId, debate_event::DUEL_JOIN);
        e.mutable_duel_action()->set_debate_id(id_);
        e.mutable_duel_action()->set_invite_code(code);
        send(e);
    }
    debate_event::DebateEvent press(int userId, debate_event::EventType type) {
        auto e = as(userId, type);
        e.mutable_duel_action()->set_debate_id(id_);
        e.mutable_duel_action()->set_turn(duel::Version(state()));
        return e;
    }

    // ---- The ordinary buttons, as the Debate page sends them ----
    void select(int userId, int claimId) {
        auto e = as(userId, debate_event::SELECT_CLAIM);
        e.mutable_select_claim()->set_claim_id(claimId);
        send(e);
    }
    // Challenge, on the claim picked.
    void challenge(int userId, int target, const std::string& words) {
        select(userId, target);
        auto c = as(userId, debate_event::SUBMIT_CHALLENGE_CLAIM);
        c.mutable_submit_challenge_claim()->set_challenge_sentence(words);
        send(c);
    }
    // Challenge, on an argument picked: "doesn't follow".
    void challengeStep(int userId, int relationId, const std::string& words) {
        auto pick = as(userId, debate_event::ADD_LINK_TO_BE_CHALLENGED);
        pick.mutable_add_link_to_be_challenged()->set_link_id(relationId);
        send(pick);
        auto c = as(userId, debate_event::SUBMIT_CHALLENGE_CLAIM);
        c.mutable_submit_challenge_claim()->set_challenge_sentence(words);
        send(c);
    }
    // Support, on one of your own claims.
    void support(int userId, int target, const std::string& words) {
        select(userId, target);
        auto e = as(userId, debate_event::ADD_CHILD_CLAIM);
        e.mutable_add_child_claim()->set_claim(words);
        send(e);
    }
    // Concede, on a challenge against you.
    debate_event::DebateEvent conceding(int userId, int challengeClaimId) {
        auto e = as(userId, debate_event::CONCEDE_CHALLENGE);
        e.mutable_concede_challenge()->set_challenge_link_id(relationOf(challengeClaimId));
        return e;
    }
    void concede(int userId, int challengeClaimId) { send(conceding(userId, challengeClaimId)); }
    // Edit, on a move not sent yet.
    void edit(int userId, int claimId, const std::string& words) {
        select(userId, claimId);
        auto e = as(userId, debate_event::SUBMIT_EDIT_CLAIM);
        e.mutable_submit_edit_claim()->set_new_claim(words);
        send(e);
    }
    // Take out, on a move not sent yet.
    void takeOut(int userId, int claimId) {
        select(userId, claimId);
        send(as(userId, debate_event::DELETE_CURRENT_STATEMENT));
    }

    // The relation a claim in the match answers through.
    int relationOf(int claimId) {
        const DuelState s = state();
        for (const auto& t : s.turns()) {
            if (t.claim_id() == claimId) return t.relation_id();
        }
        for (const auto& m : s.draft()) {
            if (m.claim_id() == claimId) return m.relation_id();
        }
        return 0;
    }
    void endTurn(int userId) { send(press(userId, debate_event::DUEL_END_TURN)); }
    // A whole turn of one challenge: to the first thing owed, or the main claim.
    void say(int userId, const std::string& words) {
        const auto due = duel::Owed(state(), userId);
        challenge(userId, due.empty() ? state().main_claim_id() : due.front(), words);
        endTurn(userId);
    }
    // Gives up the main claim to the first challenge standing against it.
    debate_event::DebateEvent concedingMain(int userId) {
        const duel::Board b = duel::Read(state());
        for (const int c : b.order) {
            if (b.ParentOf(c) == b.main && b.IsChallengeClaim(c) && b.Alive(c)) return conceding(userId, c);
        }
        return as(userId, debate_event::NONE);
    }
    // The match as `viewer`'s page is sent it.
    DuelState seen(int viewer) { return send(as(viewer, debate_event::NONE)).duel().state(); }
    // Is this claim in what `viewer` is sent?
    bool sees(int viewer, int claimId) {
        return send(as(viewer, debate_event::NONE)).collection().claims_by_id().count(claimId) > 0;
    }
    void begin() {
        create();
        join(abe_, state().invite_code());
        enter(dee_, id_);
        enter(abe_, id_);
    }
    void runOutTheClock() {
        debate::Debate d = debateOf(id_);
        d.mutable_duel()->set_deadline(1);
        wrap().updateDebateProtobuf(id_, d);
    }
    static void wordsOf(const ui::Component& c, std::string* out) {
        *out += c.id() + "\n" + c.text() + "\n";
        for (const auto& a : c.attributes()) *out += a.second + "\n";
        for (const auto& n : c.nodes()) *out += n.id() + "\n" + n.text() + "\n";
        for (const auto& child : c.children()) wordsOf(child, out);
    }
    std::string draw(const moderator_to_vr::ModeratorToVRMessage& res) {
        VRUserDatabase userDb(*db_);
        std::string out;
        const ui::Page p = LayoutGenerator::generateLayout(res, userDb);
        for (const auto& c : p.components()) wordsOf(c, &out);
        return out;
    }
    // Everything the page says to `viewer`: the ordinary page, as the site draws it.
    std::string page(int viewer) {
        const auto res = send(as(viewer, debate_event::NONE));
        EXPECT_TRUE(res.has_duel());
        return draw(res);
    }

    // ---- Give up, Agree, Concede debate, the settings ----
    void giveUp(int userId, int claimId) {
        select(userId, claimId);
        auto e = as(userId, debate_event::UNENDORSE_CLAIM);
        e.mutable_unendorse_claim()->set_claim_id(claimId);
        send(e);
    }
    void agree(int userId, int claimId) {
        select(userId, claimId);
        auto e = as(userId, debate_event::ENDORSE_CLAIM);
        e.mutable_endorse_claim()->set_claim_id(claimId);
        send(e);
    }
    void concedeDebate(int userId) { send(press(userId, debate_event::DUEL_CONCEDE)); }
    void settle(int userId, const debate::DuelSettings& x) {
        auto e = as(userId, debate_event::DUEL_SETTINGS);
        e.mutable_duel_action()->set_debate_id(id_);
        e.mutable_duel_action()->set_turn_seconds(x.turn_seconds());
        e.mutable_duel_action()->set_timeout_passes(x.timeout_passes());
        e.mutable_duel_action()->set_answers_optional(x.answers_optional());
        e.mutable_duel_action()->set_challenges_per_turn(x.challenges_per_turn());
        e.mutable_duel_action()->set_turn_limit(x.turn_limit());
        e.mutable_duel_action()->set_defender_first(x.defender_first());
        send(e);
    }
    void beginWith(const debate::DuelSettings& x) {
        create();
        settle(dee_, x);
        join(abe_, state().invite_code());
        enter(dee_, id_);
        enter(abe_, id_);
    }
    // What `viewer` is shown `name` holding about the claim (UNKNOWN: nothing).
    debate::ClaimStatus statusOf(int viewer, int claimId, const std::string& name) {
        const auto res = send(as(viewer, debate_event::NONE));
        const auto it = res.collection().claims_by_id().find(claimId);
        if (it == res.collection().claims_by_id().end()) return debate::ClaimStatus::UNDETERMINED;
        const auto st = it->second.user_statuses().find(name);
        return st == it->second.user_statuses().end() ? debate::ClaimStatus::UNDETERMINED : st->second;
    }
    int lastClaim() { return state().turns(state().turns_size() - 1).claim_id(); }

    std::string path_;
    Database* db_ = nullptr;
    DebateModerator* moderator_ = nullptr;
    int dee_ = 0, abe_ = 0, eve_ = 0, visitor_ = 0, id_ = 0;
};

TEST_F(DuelMatch, OnlyTheInviteOpensTheSeat) {
    create();
    ASSERT_EQ(state().phase(), DuelState::WAITING);
    const std::string code = state().invite_code();
    EXPECT_EQ(code.size(), 32u);
    enter(dee_, id_);
    EXPECT_NE(page(dee_).find(code), std::string::npos);  // the defender has the link
    enter(eve_, id_);
    EXPECT_EQ(page(eve_).find(code), std::string::npos);  // nobody else is shown it
    join(eve_, "guess");
    join(dee_, code);
    join(visitor_, code);  // remembered for after sign-in, not done as a visitor
    EXPECT_EQ(state().phase(), DuelState::WAITING);
    EXPECT_TRUE(wrap().getUserProtobuf(visitor_).sign_in_open());
    join(abe_, code);
    EXPECT_EQ(state().attacker_id(), abe_);
    join(eve_, code);
    EXPECT_EQ(state().attacker_id(), abe_);
}

// ---- The sign-in a visitor is asked for when they press Accept ------------

TEST_F(DuelMatch, AcceptAsksForSignInOnlyWithAnInviteThatStillWorks) {
    create();
    enter(visitor_, id_);
    EXPECT_FALSE(asked());  // reading the page asks for nothing
    join(visitor_, "");
    join(visitor_, "guess");
    EXPECT_FALSE(asked());
    join(visitor_, state().invite_code());
    EXPECT_TRUE(asked());
    // The page's own polling, and a mistyped password, leave it open.
    send(as(visitor_, debate_event::NONE));
    EXPECT_TRUE(asked());
}

TEST_F(DuelMatch, LeavingTheInviteForgetsTheSignIn) {
    create();
    auto e = as(dee_, debate_event::CREATE_DEBATE);
    e.mutable_create_debate()->set_debate_topic("Parks should open at night");
    send(e);
    const int plain = wrap().getUserDebateIds(dee_).back();
    const std::string code = state().invite_code();
    auto pressAccept = [&] {
        enter(visitor_, id_);
        join(visitor_, code);
        ASSERT_TRUE(asked());
    };
    pressAccept();
    send(as(visitor_, debate_event::CLOSE_SIGN_IN));  // Not now
    EXPECT_FALSE(asked());
    pressAccept();
    moderator_->forgetSignIn(visitor_);  // the page was closed and opened again
    EXPECT_FALSE(asked());
    pressAccept();
    enter(visitor_, plain);  // straight to an ordinary debate
    EXPECT_FALSE(asked());
    pressAccept();
    send(as(visitor_, debate_event::GO_HOME));
    EXPECT_FALSE(asked());
    // Nothing is left to run when they sign in later, for something else.
    debate_event::DebateEvent pending;
    EXPECT_FALSE(moderator_->takePendingSignIn(visitor_, eve_, &pending));
    EXPECT_EQ(state().phase(), DuelState::WAITING);
}

TEST_F(DuelMatch, ATakenOrFinishedMatchForgetsTheSignIn) {
    create();
    const std::string code = state().invite_code();
    enter(visitor_, id_);
    join(visitor_, code);
    ASSERT_TRUE(asked());
    join(abe_, code);  // somebody else was quicker
    send(as(visitor_, debate_event::NONE));
    EXPECT_FALSE(asked());
    join(visitor_, code);
    EXPECT_FALSE(asked());
    enter(abe_, id_);
    enter(dee_, id_);
    say(abe_, "Buses can't carry everyone");
    send(concedingMain(dee_));
    ASSERT_EQ(state().phase(), DuelState::OVER);
    join(visitor_, code);
    EXPECT_FALSE(asked());
}

// The other presses that ask for a sign-in are forgotten the same way, and
// signing in at once still carries the press out.
TEST_F(DuelMatch, OtherSignInsAlsoEndWithThePage) {
    create();
    auto e = as(dee_, debate_event::CREATE_DEBATE);
    e.mutable_create_debate()->set_debate_topic("Parks should open at night");
    send(e);
    const int plain = wrap().getUserDebateIds(dee_).back();
    enter(visitor_, plain);
    auto agree = as(visitor_, debate_event::ENDORSE_CLAIM);
    agree.mutable_endorse_claim()->set_claim_id(debateOf(plain).root_claim_id());
    send(agree);
    ASSERT_TRUE(asked());
    send(as(visitor_, debate_event::GO_HOME));
    EXPECT_FALSE(asked());
    enter(visitor_, id_);
    join(visitor_, state().invite_code());
    debate_event::DebateEvent pending;
    ASSERT_TRUE(moderator_->takePendingSignIn(visitor_, eve_, &pending));
    send(pending);
    EXPECT_EQ(state().attacker_id(), eve_);
    EXPECT_FALSE(asked());
    // An account is never touched.
    moderator_->forgetSignIn(eve_);
    EXPECT_EQ(wrap().getUserProtobuf(eve_).username(), "eve");
}

TEST_F(DuelMatch, AFullMatch) {
    begin();
    enter(eve_, id_);
    const int root = state().main_claim_id();
    challenge(dee_, root, "Out of turn");
    EXPECT_EQ(notice(dee_), "It isn't your turn.");
    EXPECT_EQ(state().draft_size(), 0);
    challenge(abe_, root, "Buses can't carry everyone");
    challenge(abe_, root, "Deliveries need roads");
    // Written, not sent: the writer has them, nobody else does.
    ASSERT_EQ(state().draft_size(), 2);
    const int c1 = state().draft(0).claim_id(), c2 = state().draft(1).claim_id();
    EXPECT_TRUE(sees(abe_, c1));
    EXPECT_FALSE(sees(dee_, c1));
    EXPECT_FALSE(sees(eve_, c2));
    endTurn(abe_);
    ASSERT_EQ(state().turns_size(), 2);
    EXPECT_EQ(state().turn_user_id(), dee_);
    EXPECT_EQ(state().turns(0).claim_id(), c1);
    EXPECT_EQ(wrap().getClaimById(c1).sentence(), "Buses can't carry everyone");
    EXPECT_TRUE(sees(dee_, c1));
    EXPECT_TRUE(sees(eve_, c2));

    endTurn(dee_);
    // Refused, and said on the page until it is fixed.
    EXPECT_EQ(state().turn_user_id(), dee_);
    EXPECT_NE(page(dee_).find("You can't end your turn yet. Answer the 2 challenges still open against you first."),
              std::string::npos);
    challenge(dee_, c1, "");
    EXPECT_EQ(notice(dee_), "Write your challenge first.");
    EXPECT_EQ(state().draft_size(), 0);
    challengeStep(dee_, state().turns(0).relation_id(), "Nobody said buses would");
    support(dee_, root, "Most trips are short");
    challenge(dee_, c2, "Vans can use them at night");
    ASSERT_EQ(state().draft_size(), 3);
    endTurn(dee_);
    ASSERT_EQ(state().turns_size(), 5);
    // Each is the ordinary kind: the step challenge aimed at the first
    // challenge's relation, the reason a support under the main claim.
    const auto step = wrap().getLinkById(state().turns(2).relation_id());
    EXPECT_EQ(state().turns(2).kind(), DuelTurn::CHALLENGE_STEP);
    EXPECT_EQ(step.to_case(), debate::Relationship::kToRelationId);
    EXPECT_EQ(step.to_relation_id(), state().turns(0).relation_id());
    EXPECT_EQ(state().turns(3).kind(), DuelTurn::SUPPORT);
    const auto reason = wrap().getLinkById(state().turns(3).relation_id());
    EXPECT_EQ(reason.to_claim_id(), root);
    EXPECT_EQ(state().turns(4).target_claim_id(), c2);

    // The attacker gives up the first challenge's step and challenges the reply.
    concede(abe_, state().turns(2).claim_id());
    EXPECT_EQ(state().draft_size(), 1);  // made when the turn ends
    challenge(abe_, state().turns(4).claim_id(), "Night deliveries are loud");
    endTurn(abe_);
    EXPECT_EQ(state().turns(5).kind(), DuelTurn::CONCEDE);
    EXPECT_TRUE(state().turns(5).on_step());
    EXPECT_EQ(state().turn_user_id(), dee_);

    auto concession = concedingMain(dee_);
    send(concession);
    EXPECT_EQ(state().ending(), DuelState::MAIN_CLAIM_CONCEDED);
    const int played = state().turns_size();
    send(concession);  // pressed twice
    EXPECT_EQ(state().turns_size(), played);
    const std::string over = page(abe_);
    EXPECT_NE(over.find("dee conceded the main claim."), std::string::npos);
    EXPECT_EQ(over.find("didn't answer"), std::string::npos);
    EXPECT_EQ(moves(id_).back(), debate::CONCEDE);
}

TEST_F(DuelMatch, TheBoxSaysWhatToDoNext) {
    begin();
    const int root = state().main_claim_id();
    auto has = [&](int viewer, const std::string& words) { return page(viewer).find(words) != std::string::npos; };
    EXPECT_TRUE(has(abe_, "Your turn. Challenge any of dee's claims, or say you have no further challenge."));
    EXPECT_TRUE(has(abe_, "I have no further challenge"));
    EXPECT_TRUE(has(dee_, "abe is taking their turn."));
    challenge(abe_, root, "Buses can't carry everyone");
    EXPECT_TRUE(has(abe_, "Your turn. 1 move is ready. End your turn to send them to dee."));
    EXPECT_TRUE(has(abe_, "End turn and send 1 move"));
    challenge(abe_, root, "Deliveries need roads");
    endTurn(abe_);
    const int c1 = state().turns(0).claim_id(), c2 = state().turns(1).claim_id();
    EXPECT_TRUE(has(dee_, "Your turn. Answer 2 challenges, then end your turn."));
    // Each one owed opens its card on the Debate view, from either tab.
    EXPECT_TRUE(has(dee_, "briefOpenClaim_" + std::to_string(c1) + "\n"));
    EXPECT_TRUE(has(dee_, "briefOpenClaim_" + std::to_string(c2) + "\n"));
    endTurn(dee_);
    EXPECT_TRUE(has(dee_, "You can't end your turn yet. Answer the 2 challenges still open against you first."));
    challenge(dee_, c1, "Most trips are short");
    // Still said, and worked out afresh, until it is fixed.
    EXPECT_TRUE(has(dee_, "You can't end your turn yet. Answer the 1 challenge still open against you first."));
    EXPECT_TRUE(has(dee_, "Your turn. Answer 1 challenge, then end your turn."));
    EXPECT_TRUE(has(dee_, "Most trips are short"));
    challengeStep(dee_, state().turns(1).relation_id(), "Deliveries can come at night");
    EXPECT_FALSE(has(dee_, "You can't end your turn yet."));
    EXPECT_TRUE(has(dee_, "Your turn. 2 moves are ready. End your turn to send them to abe."));
    // The opponent sees none of it, only that the turn is being taken.
    EXPECT_FALSE(has(abe_, "Most trips are short"));
    EXPECT_TRUE(has(abe_, "dee is taking their turn."));
}

// The ordinary page, with the ordinary buttons: only the player taking their
// turn has any, and their unsent moves are on their page alone.
TEST_F(DuelMatch, OnlyThePlayerTakingTheirTurnHasButtons) {
    begin();
    enter(eve_, id_);
    const int root = state().main_claim_id();
    challenge(abe_, root, "Buses can't carry everyone");
    ASSERT_EQ(state().draft_size(), 1);
    const int c1 = state().draft(0).claim_id();
    select(abe_, c1);
    const std::string mine = page(abe_);
    EXPECT_NE(mine.find("Only you can see this until you end your turn."), std::string::npos);
    EXPECT_NE(mine.find("[\"" + std::to_string(c1) + "\"]"), std::string::npos);  // drawn dashed
    EXPECT_NE(mine.find("editClaimButton\n"), std::string::npos);
    EXPECT_NE(mine.find("deleteStatementButton\nTake out"), std::string::npos);
    for (const int other : {dee_, eve_}) {
        select(other, root);
        const std::string theirs = page(other);
        EXPECT_EQ(theirs.find("Buses can't carry everyone"), std::string::npos);
        EXPECT_EQ(theirs.find("challengeClaimButton\n"), std::string::npos);
        EXPECT_EQ(theirs.find("addChildClaimButton\n"), std::string::npos);
    }
    endTurn(abe_);
    // Sent: everybody reads it; the defender may now act on it.
    select(eve_, c1);
    const std::string watching = page(eve_);
    EXPECT_NE(watching.find("Buses can't carry everyone"), std::string::npos);
    EXPECT_EQ(watching.find("challengeClaimButton\n"), std::string::npos);
    EXPECT_EQ(watching.find("Only you can see this"), std::string::npos);
    select(dee_, c1);
    const std::string defending = page(dee_);
    EXPECT_NE(defending.find("challengeClaimButton\n"), std::string::npos);
    EXPECT_NE(defending.find("concedeChallengeButton_"), std::string::npos);
    // Agree ("this is right"), but no Disagree, and no model.
    EXPECT_NE(defending.find("endorseClaimButton_" + std::to_string(c1) + "\nAgree"), std::string::npos);
    EXPECT_EQ(defending.find("disagreeClaimButton"), std::string::npos);
    EXPECT_EQ(defending.find("chatColumn"), std::string::npos);
}

TEST_F(DuelMatch, TheTurnBeingWrittenIsTheWritersAlone) {
    begin();
    enter(eve_, id_);
    challenge(abe_, state().main_claim_id(), "Buses can't carry everyone");
    EXPECT_EQ(seen(abe_).draft_size(), 1);
    EXPECT_EQ(seen(abe_).draft(0).claim(), "Buses can't carry everyone");
    EXPECT_EQ(seen(dee_).draft_size(), 0);
    EXPECT_EQ(seen(eve_).draft_size(), 0);
    EXPECT_EQ(page(dee_).find("Buses can't carry everyone"), std::string::npos);
    endTurn(abe_);
    support(dee_, state().main_claim_id(), "Most trips are short");
    EXPECT_EQ(seen(abe_).draft_size(), 0);
    EXPECT_EQ(seen(dee_).draft_size(), 1);
}

// Edit and Take out work on moves not sent yet, and nothing else.
TEST_F(DuelMatch, OnlyUnsentMovesChange) {
    begin();
    const int root = state().main_claim_id();
    challenge(abe_, root, "Buses cant carry everyone");
    const int c1 = state().draft(0).claim_id();
    edit(abe_, c1, "Buses can't carry everyone");
    EXPECT_EQ(state().draft(0).claim(), "Buses can't carry everyone");
    EXPECT_EQ(wrap().getClaimById(c1).sentence(), "Buses can't carry everyone");
    challenge(abe_, root, "Deliveries need roads");
    const int c2 = state().draft(1).claim_id();
    takeOut(abe_, c2);
    ASSERT_EQ(state().draft_size(), 1);
    // Gone from every page, the writer's too, for good.
    EXPECT_FALSE(sees(abe_, c2));
    EXPECT_EQ(state().unsent_claim_ids_size(), 1);
    endTurn(abe_);
    EXPECT_FALSE(sees(dee_, c2));
    EXPECT_EQ(state().turns_size(), 1);
    // What was sent stays as it was.
    challenge(dee_, c1, "Most trips are short");
    endTurn(dee_);
    edit(abe_, c1, "Rewritten");
    EXPECT_EQ(notice(abe_), "What you have sent stays as it is. You can change only moves not sent yet.");
    takeOut(abe_, c1);
    EXPECT_EQ(notice(abe_), "What you have sent stays in the match. You can take out only moves not sent yet.");
    EXPECT_EQ(wrap().getClaimById(c1).sentence(), "Buses can't carry everyone");
    EXPECT_TRUE(sees(dee_, c1));
}

TEST_F(DuelMatch, TheTurnRulesHoldOnTheOrdinaryButtons) {
    begin();
    const int root = state().main_claim_id();
    // A reason goes only under your own claims.
    support(abe_, root, "Snuck in");
    EXPECT_EQ(notice(abe_), "You can add reasons only under your own claims.");
    // Three new challenges a turn.
    challenge(abe_, root, "One");
    challenge(abe_, root, "Two");
    challenge(abe_, root, "Three");
    challenge(abe_, root, "Four");
    EXPECT_EQ(state().draft_size(), 3);
    EXPECT_EQ(notice(abe_), "You can make 3 new challenges a turn. Answers to challenges against you don't count.");
    // Opening the form is refused the same way, before anything is typed.
    select(abe_, root);
    send(as(abe_, debate_event::START_CHALLENGE_CLAIM));
    EXPECT_EQ(notice(abe_), "You can make 3 new challenges a turn. Answers to challenges against you don't count.");
}

TEST_F(DuelMatch, APressFromAnOldPageDoesNothing) {
    begin();
    challenge(abe_, state().main_claim_id(), "Buses can't carry everyone");
    auto remove = press(abe_, debate_event::DUEL_UNDRAFT);
    remove.mutable_duel_action()->set_draft_id(state().draft(0).id());
    send(remove);
    EXPECT_EQ(state().draft_size(), 0);
    send(remove);
    EXPECT_EQ(state().draft_size(), 0);
    challenge(abe_, state().main_claim_id(), "Deliveries need roads");
    const auto end = press(abe_, debate_event::DUEL_END_TURN);
    send(end);
    send(end);
    EXPECT_EQ(state().turn_number(), 1);
    EXPECT_EQ(state().turns_size(), 1);
}

TEST_F(DuelMatch, TheClockEndsItOnTheNextLook) {
    begin();
    say(abe_, "Buses can't carry everyone");
    challenge(dee_, state().turns(0).claim_id(), "Too late");
    ASSERT_EQ(state().draft_size(), 1);
    const int late = state().draft(0).claim_id();
    runOutTheClock();
    endTurn(dee_);
    EXPECT_EQ(state().ending(), DuelState::DID_NOT_ANSWER);
    EXPECT_EQ(state().ended_by(), dee_);
    EXPECT_EQ(state().draft_size(), 0);
    EXPECT_EQ(moves(id_).back(), debate::TIMEOUT);
    // What was never sent stays unsent, for everybody.
    EXPECT_FALSE(sees(dee_, late));
    EXPECT_FALSE(sees(abe_, late));
    const std::string p = page(abe_);
    EXPECT_NE(p.find("dee didn't answer in time."), std::string::npos);
    EXPECT_NE(p.find("doesn't show the claim is true or false"), std::string::npos);
    EXPECT_EQ(p.find("dee conceded"), std::string::npos);
    EXPECT_EQ(p.find("Too late"), std::string::npos);
}

TEST_F(DuelMatch, TheAttackerCanStop) {
    begin();
    say(abe_, "Buses can't carry everyone");
    say(dee_, "Nobody said buses would");
    send(press(abe_, debate_event::DUEL_STOP));
    EXPECT_EQ(state().phase(), DuelState::ACTIVE);  // owes an answer
    concede(abe_, state().turns(1).claim_id());
    send(press(abe_, debate_event::DUEL_STOP));
    EXPECT_EQ(state().ending(), DuelState::NO_FURTHER_CHALLENGE);
    EXPECT_EQ(state().turns(2).kind(), DuelTurn::CONCEDE);  // published with it
    EXPECT_EQ(moves(id_).back(), debate::REST);
}

TEST_F(DuelMatch, JustLookingAppliesTheClock) {
    begin();
    runOutTheClock();
    page(dee_);
    EXPECT_EQ(state().ended_by(), abe_);
}

TEST_F(DuelMatch, WhatIsntAMoveIsRefused) {
    begin();
    say(abe_, "Buses can't carry everyone");
    const int root = state().main_claim_id();
    const int first = state().turns(0).claim_id();
    const int link = state().turns(0).relation_id();
    const std::string before = debateOf(id_).SerializeAsString();
    const size_t movesBefore = moves(id_).size();
    enter(eve_, id_);
    // The one waiting and the one watching may change nothing.
    for (const int who : {abe_, eve_}) {
        support(who, who == abe_ ? first : root, "Snuck in");
        challenge(who, root, "Snuck in");
        edit(who, first, "Rewritten");
        takeOut(who, first);
        concede(who, first);
    }
    // In any turn: no "I disagree", no rewiring, no leaving or deleting the
    // match; and Agree only in your own turn.
    for (const int who : {dee_, abe_, eve_}) {
        auto agree = as(who, who == dee_ ? debate_event::DISAGREE_CLAIM : debate_event::ENDORSE_CLAIM);
        if (who == dee_) agree.mutable_disagree_claim()->set_claim_id(first);
        else agree.mutable_endorse_claim()->set_claim_id(first);
        send(agree);
        auto unlink = as(who, debate_event::DELETE_LINK);
        unlink.mutable_delete_link()->set_link_id(link);
        send(unlink);
        auto leave = as(who, debate_event::LEAVE_DEBATE);
        leave.mutable_leave_debate()->set_debate_id(id_);
        send(leave);
        auto remove = as(who, debate_event::DELETE_DEBATE);
        remove.mutable_delete_debate()->set_debate_id(id_);
        send(remove);
    }
    EXPECT_EQ(notice(dee_), "That isn't a move in a 1v1 match.");
    edit(dee_, root, "Rewritten");
    takeOut(dee_, first);
    send(as(dee_, debate_event::CLEAR_DEBATES));
    // From the home page, naming a claim in the match.
    send(as(eve_, debate_event::GO_HOME));
    auto agree = as(eve_, debate_event::ENDORSE_CLAIM);
    agree.mutable_endorse_claim()->set_claim_id(first);
    send(agree);

    EXPECT_EQ(debateOf(id_).SerializeAsString(), before);
    EXPECT_EQ(wrap().getStatementsForDebate(id_).size(), 2u);
    EXPECT_EQ(moves(id_).size(), movesBefore);
    EXPECT_EQ(wrap().getClaimById(first).sentence(), "Buses can't carry everyone");
    EXPECT_EQ(wrap().getClaimById(root).sentence(), "Cities should ban cars");
    EXPECT_EQ(wrap().getLinkById(link).id(), link);
    EXPECT_EQ(wrap().findUsersInDebate(id_).size(), 2u);
}

TEST_F(DuelMatch, TheCreatorCanDeleteItUntilSomebodyJoins) {
    create();
    auto remove = as(dee_, debate_event::DELETE_DEBATE);
    remove.mutable_delete_debate()->set_debate_id(id_);
    send(remove);
    EXPECT_EQ(debateOf(id_).id(), 0);
}

TEST_F(DuelMatch, TheListShowsItToItsPlayersAsAMatch) {
    begin();
    const auto res = send(as(abe_, debate_event::GO_HOME));
    bool found = false;
    for (const auto& t : res.debate_list().topics()) {
        if (t.id() != id_) continue;
        found = true;
        EXPECT_TRUE(t.duel_your_turn());
        EXPECT_EQ(t.duel_line().rfind("Your turn, 4", 0), 0u) << t.duel_line();
        EXPECT_EQ(t.owing_size(), 0);
    }
    EXPECT_TRUE(found);
}

// The same presses as ever, on a debate that isn't a match: nothing is locked,
// nobody is on a clock, and silence counts for nothing.
TEST_F(DuelMatch, AnOrdinaryDebateIsUnchanged) {
    begin();  // a match exists alongside
    auto e = as(dee_, debate_event::CREATE_DEBATE);
    e.mutable_create_debate()->set_debate_topic("Parks should open at night");
    send(e);
    const int plain = wrap().getUserDebateIds(dee_).back();
    ASSERT_NE(plain, id_);
    EXPECT_FALSE(debateOf(plain).has_duel());
    const int root = debateOf(plain).root_claim_id();

    auto oppose = [&](int who, int target, const std::string& words) {
        challenge(who, target, words);
        return selected(who);
    };
    enter(abe_, plain);
    enter(eve_, plain);
    enter(dee_, plain);
    const int one = oppose(abe_, root, "Crime");
    const int two = oppose(abe_, root, "Noise");  // two open at once, same person
    const int three = oppose(eve_, root, "Cost");  // and anybody may add one
    EXPECT_NE(one, two);
    EXPECT_NE(two, three);
    // The creator, with three unanswered against them, may still add a claim.
    support(dee_, root, "Shift workers need them");
    auto agree = as(eve_, debate_event::ENDORSE_CLAIM);
    agree.mutable_endorse_claim()->set_claim_id(one);
    const auto res = send(agree);
    EXPECT_FALSE(res.has_duel());
    EXPECT_EQ(wrap().getStatementsForDebate(plain).size(), 5u);
    const std::vector<debate::MoveType> want = {
        debate::ASSERT, debate::ASSERT, debate::OPPOSE, debate::ASSERT, debate::OPPOSE, debate::ASSERT,
        debate::OPPOSE, debate::ASSERT, debate::ASSERT, debate::ACCEPT};
    EXPECT_EQ(moves(plain), want);
    // Its page is the ordinary one: no match box, nobody's moves hidden.
    select(abe_, root);
    const std::string out = draw(send(as(abe_, debate_event::NONE)));
    EXPECT_EQ(out.find("duelBar"), std::string::npos);
    EXPECT_NE(out.find("Shift workers need them"), std::string::npos);
    // A match's presses do nothing to it.
    auto stray = as(abe_, debate_event::DUEL_END_TURN);
    stray.mutable_duel_action()->set_debate_id(plain);
    send(stray);
    EXPECT_FALSE(debateOf(plain).has_duel());
    EXPECT_EQ(moves(plain).size(), want.size());
    auto remove = as(dee_, debate_event::DELETE_DEBATE);
    remove.mutable_delete_debate()->set_debate_id(plain);
    send(remove);
    EXPECT_EQ(debateOf(plain).id(), plain) << "others have moved in it, so its creator can't delete it";
}

// ---------------------------------------------------------------------------
// Giving up a part, agreeing, conceding the debate, the creator's settings
// ---------------------------------------------------------------------------

TEST_F(DuelMatch, GivingUpAPartLeavesTheRestStanding) {
    begin();
    const int root = state().main_claim_id();
    say(abe_, "Buses can't carry everyone");        // turn 1: against the main claim
    const int c1 = lastClaim();
    support(dee_, root, "Cars kill thousands");       // turn 2: two reasons, and an answer
    const int r1 = state().draft(0).claim_id();
    support(dee_, root, "Cities with fewer cars are healthier");
    const int r2 = state().draft(1).claim_id();
    challenge(dee_, c1, "Buses already carry most commuters");
    const int d1 = state().draft(2).claim_id();
    endTurn(dee_);
    ASSERT_EQ(state().turn_user_id(), abe_);
    challenge(abe_, d1, "Not in most American cities");  // turn 3
    challenge(abe_, r1, "Most of those deaths are on highways");
    endTurn(abe_);
    // Turn 4: dee gives up the answer, and so owes the first challenge again,
    // and answers it higher up instead: "true, but it doesn't follow".
    giveUp(dee_, d1);
    EXPECT_EQ(notice(dee_), "");
    EXPECT_EQ(duel::EndTurnProblem(state(), dee_, 0).empty(), false);
    challengeStep(dee_, relationOf(c1), "Fewer buses is a reason to add buses");
    giveUp(dee_, r1);
    endTurn(dee_);
    const DuelState s = state();
    EXPECT_EQ(s.phase(), DuelState::ACTIVE);
    EXPECT_EQ(s.turn_user_id(), abe_);
    const duel::Board b = duel::Read(s);
    EXPECT_FALSE(b.Alive(d1));
    EXPECT_FALSE(b.Alive(r1));
    EXPECT_TRUE(b.Alive(r2));
    EXPECT_TRUE(b.Alive(root));
    // Nothing is inferred: the main claim stays dee's, the parts given up
    // are false for dee, and abe is never shown as holding anything false.
    for (const int viewer : {dee_, abe_, eve_}) {
        enter(viewer, id_);
        EXPECT_EQ(statusOf(viewer, root, "dee"), debate::ClaimStatus::TRUE_CLAIM);
        EXPECT_EQ(statusOf(viewer, r2, "dee"), debate::ClaimStatus::TRUE_CLAIM);
        EXPECT_EQ(statusOf(viewer, d1, "dee"), debate::ClaimStatus::FALSE_CLAIM);
        EXPECT_EQ(statusOf(viewer, r1, "dee"), debate::ClaimStatus::FALSE_CLAIM);
        EXPECT_EQ(statusOf(viewer, root, "abe"), debate::ClaimStatus::UNDETERMINED);
        EXPECT_EQ(statusOf(viewer, c1, "abe"), debate::ClaimStatus::TRUE_CLAIM);
    }
    EXPECT_NE(page(eve_).find("Gave up: "), std::string::npos);
}

TEST_F(DuelMatch, GivingUpIsAMoveOfTheTurnAndCanBeTakenOut) {
    begin();
    const int root = state().main_claim_id();
    say(abe_, "Buses can't carry everyone");
    const int c1 = lastClaim();
    support(dee_, root, "Cars kill thousands");
    const int r1 = state().draft(0).claim_id();
    challenge(dee_, c1, "Buses carry most commuters");
    endTurn(dee_);
    say(abe_, "Not in most cities");
    // Only your own sent claims, and never the main one.
    giveUp(dee_, c1);
    EXPECT_EQ(notice(dee_), "You can give up only your own claims.");
    giveUp(dee_, root);
    EXPECT_EQ(notice(dee_), "Giving up the main claim gives up the match. Use \"Concede debate\".");
    giveUp(dee_, r1);
    ASSERT_EQ(state().draft_size(), 1);
    EXPECT_EQ(state().draft(0).kind(), DuelTurn::GIVE_UP);
    giveUp(dee_, r1);
    EXPECT_EQ(notice(dee_), "You've already given that up this turn.");
    // Unsent, so abe's page still has dee holding it.
    EXPECT_EQ(statusOf(abe_, r1, "dee"), debate::ClaimStatus::TRUE_CLAIM);
    EXPECT_EQ(statusOf(dee_, r1, "dee"), debate::ClaimStatus::FALSE_CLAIM);
    auto remove = press(dee_, debate_event::DUEL_UNDRAFT);
    remove.mutable_duel_action()->set_draft_id(state().draft(0).id());
    send(remove);
    EXPECT_EQ(state().draft_size(), 0);
    EXPECT_EQ(statusOf(dee_, r1, "dee"), debate::ClaimStatus::TRUE_CLAIM);
}

TEST_F(DuelMatch, AgreeingAChallengeStillLetsYouSayItDoesntFollow) {
    begin();
    const int root = state().main_claim_id();
    say(abe_, "Buses can't carry everyone");
    const int c1 = lastClaim();
    auto accepted = [&] {
        const auto all = moves(id_);
        return std::count(all.begin(), all.end(), debate::ACCEPT);
    };
    const long accepts = accepted();
    agree(dee_, c1);
    EXPECT_EQ(notice(dee_), "");
    ASSERT_EQ(state().draft_size(), 1);
    EXPECT_EQ(state().draft(0).kind(), DuelTurn::AGREE);
    // Agreed it's true, so not "it's false"; but its step is still open.
    challenge(dee_, c1, "It's wrong");
    EXPECT_EQ(notice(dee_), "You agreed that's true. You can still say it doesn't follow.");
    EXPECT_EQ(state().draft_size(), 1);
    EXPECT_FALSE(duel::EndTurnProblem(state(), dee_, 0).empty());
    challengeStep(dee_, relationOf(c1), "Then add buses; that's no reason to keep cars");
    EXPECT_EQ(state().draft_size(), 2);
    endTurn(dee_);
    const DuelState s = state();
    EXPECT_EQ(s.phase(), DuelState::ACTIVE);
    EXPECT_EQ(s.turn_user_id(), abe_);
    EXPECT_TRUE(duel::Read(s).Alive(root));
    EXPECT_TRUE(duel::Read(s).Agreed(c1, dee_));
    // The log has the ordinary Agree; the page has dee holding it, and the
    // main claim still dee's.
    EXPECT_EQ(accepted(), accepts + 1);
    EXPECT_EQ(statusOf(abe_, c1, "dee"), debate::ClaimStatus::TRUE_CLAIM);
    EXPECT_EQ(statusOf(abe_, root, "dee"), debate::ClaimStatus::TRUE_CLAIM);
    EXPECT_NE(page(abe_).find("Agreed this is true: "), std::string::npos);
    // Abe now owes the step challenge, not the agreed one.
    EXPECT_EQ(duel::Owed(s, abe_).size(), 1u);
    // The main claim can't be agreed: that's conceding.
    agree(abe_, root);
    EXPECT_EQ(notice(abe_), "Agreeing with the main claim gives up the match. Use \"Concede debate\".");
}

TEST_F(DuelMatch, EitherPlayerCanConcedeTheDebateInTheirTurn) {
    begin();
    concedeDebate(dee_);  // not dee's turn
    EXPECT_EQ(state().phase(), DuelState::ACTIVE);
    challenge(abe_, state().main_claim_id(), "Buses can't carry everyone");
    concedeDebate(abe_);
    DuelState s = state();
    EXPECT_EQ(s.phase(), DuelState::OVER);
    EXPECT_EQ(s.ending(), DuelState::DEBATE_CONCEDED);
    EXPECT_EQ(s.ended_by(), abe_);
    EXPECT_EQ(s.draft_size(), 0);
    enter(eve_, id_);
    EXPECT_NE(page(eve_).find("abe conceded the debate."), std::string::npos);

    // The defender's is the same as conceding the main claim.
    TearDown();
    SetUp();
    begin();
    say(abe_, "Buses can't carry everyone");
    concedeDebate(dee_);
    s = state();
    EXPECT_EQ(s.ending(), DuelState::MAIN_CLAIM_CONCEDED);
    EXPECT_EQ(s.ended_by(), dee_);
}

TEST_F(DuelMatch, TheCreatorPicksTheSettingsUntilSomebodyAccepts) {
    create();
    debate::DuelSettings x;
    x.set_turn_seconds(600);
    x.set_challenges_per_turn(1);
    x.set_defender_first(true);
    settle(abe_, x);  // not the creator
    EXPECT_EQ(state().settings().turn_seconds(), 0);
    debate::DuelSettings odd = x;
    odd.set_turn_seconds(12345);
    settle(dee_, odd);
    EXPECT_EQ(notice(dee_), "Pick one of the choices offered.");
    EXPECT_EQ(state().settings().turn_seconds(), 0);
    settle(dee_, x);
    EXPECT_EQ(state().settings().turn_seconds(), 600);
    // The invited player reads them before accepting.
    duel::RequestedInvite() = state().invite_code();
    enter(abe_, id_);
    const std::string invited = page(abe_);
    EXPECT_NE(invited.find("Time per turn: 10 minutes"), std::string::npos);
    EXPECT_NE(invited.find("Who takes the first turn: The defender"), std::string::npos);
    duel::RequestedInvite().clear();
    join(abe_, state().invite_code());
    // Fixed now; and the defender moves first, with ten minutes.
    x.set_turn_seconds(-1);
    settle(dee_, x);
    EXPECT_EQ(notice(dee_), "The settings are fixed once someone has accepted.");
    const DuelState s = state();
    EXPECT_EQ(s.settings().turn_seconds(), 600);
    EXPECT_EQ(s.turn_user_id(), dee_);
    EXPECT_LE(s.deadline() - std::time(nullptr), 600);
    EXPECT_GT(s.deadline() - std::time(nullptr), 500);
    enter(dee_, id_);
    EXPECT_NE(page(dee_).find("You can make 1 new challenge a turn."), std::string::npos);
}

TEST_F(DuelMatch, OneChallengeATurnAndNoClock) {
    debate::DuelSettings x;
    x.set_turn_seconds(-1);
    x.set_challenges_per_turn(1);
    beginWith(x);
    EXPECT_EQ(state().deadline(), 0);
    challenge(abe_, state().main_claim_id(), "Buses can't carry everyone");
    challenge(abe_, state().main_claim_id(), "Deliveries need trucks");
    EXPECT_EQ(notice(abe_).rfind("You can make 1 new challenge a turn.", 0), 0u);
    endTurn(abe_);
    EXPECT_EQ(state().turn_user_id(), dee_);
    EXPECT_EQ(state().deadline(), 0);
    EXPECT_NE(page(dee_).find("No time limit on this turn."), std::string::npos);
}

TEST_F(DuelMatch, WithAnswersOptionalATurnCanLeaveChallengesOpen) {
    debate::DuelSettings x;
    x.set_answers_optional(true);
    beginWith(x);
    say(abe_, "Buses can't carry everyone");
    const int c1 = lastClaim();
    EXPECT_EQ(duel::EndTurnProblem(state(), dee_, 0), "");
    endTurn(dee_);
    EXPECT_EQ(state().turn_user_id(), abe_);
    // Still marked unanswered.
    EXPECT_EQ(duel::Owed(state(), dee_), std::vector<int>{c1});
    EXPECT_NE(page(abe_).find("You can end your turn with challenges against you unanswered."), std::string::npos);
}

TEST_F(DuelMatch, ATurnLimitEndsItWithNoWinnerNamed) {
    debate::DuelSettings x;
    x.set_turn_limit(10);
    beginWith(x);
    enter(eve_, id_);
    for (int i = 0; i < 10; ++i) say(i % 2 == 0 ? abe_ : dee_, "Point " + std::to_string(i));
    const DuelState s = state();
    EXPECT_EQ(s.phase(), DuelState::OVER);
    EXPECT_EQ(s.ending(), DuelState::TURN_LIMIT);
    EXPECT_EQ(s.ended_by(), 0);
    const std::string seen = page(eve_);
    EXPECT_NE(seen.find("The match reached its limit of 10 turns."), std::string::npos);
    EXPECT_NE(seen.find("abe had not answered:"), std::string::npos);
    EXPECT_NE(seen.find("dee had answered everything."), std::string::npos);
}

TEST_F(DuelMatch, WhenTimeRunsOutTheTurnCanPass) {
    debate::DuelSettings x;
    x.set_timeout_passes(true);
    beginWith(x);
    challenge(abe_, state().main_claim_id(), "Buses can't carry everyone");
    const int drafted = state().draft(0).claim_id();
    enter(eve_, id_);
    runOutTheClock();
    const DuelState s = seen(eve_);
    EXPECT_EQ(s.phase(), DuelState::ACTIVE);
    EXPECT_EQ(s.turn_user_id(), dee_);
    EXPECT_EQ(s.turns(s.turns_size() - 1).kind(), DuelTurn::TIMED_OUT);
    EXPECT_GT(state().deadline(), std::time(nullptr));
    EXPECT_FALSE(sees(dee_, drafted));
    EXPECT_FALSE(sees(abe_, drafted));
    // Not a concession, and not in the log as time running out of the match.
    for (const auto m : moves(id_)) EXPECT_NE(m, debate::TIMEOUT);
}

TEST_F(DuelMatch, TheTurnPanelHasEndTurnAndConcedeDebate) {
    begin();
    std::string mine = page(abe_);
    EXPECT_NE(mine.find("duelDock"), std::string::npos);
    EXPECT_NE(mine.find("duelConcede_"), std::string::npos);
    EXPECT_NE(mine.find("You give up the whole debate. dee wins. This can't be undone."), std::string::npos);
    // Not the waiting player's or a reader's.
    EXPECT_EQ(page(dee_).find("duelDock"), std::string::npos);
    enter(eve_, id_);
    EXPECT_EQ(page(eve_).find("duelDock"), std::string::npos);
    // End turn says what's in its way.
    say(abe_, "Buses can't carry everyone");
    const std::string dees = page(dee_);
    EXPECT_NE(dees.find("You can't end your turn yet. Answer the 1 challenge still open against you first."), std::string::npos);
    EXPECT_NE(dees.find("1 challenge to answer"), std::string::npos);
}

TEST_F(DuelMatch, TheBriefTellsTheMatchAsItWent) {
    begin();
    const int root = state().main_claim_id();
    challenge(abe_, root, "Students who work can't keep up");
    const int c1 = state().draft(0).claim_id();
    challenge(abe_, root, "Homework repeats class");
    const int c2 = state().draft(1).claim_id();
    endTurn(abe_);
    agree(dee_, c1);
    challengeStep(dee_, relationOf(c1), "Then lighten their load");
    const int s1 = state().draft(1).claim_id();
    challenge(dee_, c2, "Practice builds skill");
    endTurn(dee_);
    giveUp(abe_, c2);
    challenge(abe_, s1, "Schools can't tell who works");
    endTurn(abe_);
    enter(eve_, id_);
    send(as(eve_, debate_event::GO_TO_BRIEF));
    const std::string brief = page(eve_);
    ASSERT_NE(brief.find("briefSiteMoves_"), std::string::npos);
    EXPECT_NE(brief.find("dee agreed this is true."), std::string::npos);
    EXPECT_NE(brief.find("dee said it doesn't follow: Then lighten their load"), std::string::npos);
    EXPECT_NE(brief.find("abe gave up \xE2\x80\x9CHomework repeats class\xE2\x80\x9D."), std::string::npos);
    // At the end of its thread, after the reply to it.
    EXPECT_LT(brief.find("Practice builds skill"), brief.find("abe gave up \xE2\x80\x9CHomework"));
    EXPECT_NE(brief.find("dee has not replied to this yet."), std::string::npos);
    EXPECT_NE(brief.find("Waiting on dee (marked above)."), std::string::npos);
    EXPECT_NE(brief.find("abe gave up the challenge it answers."), std::string::npos);
    EXPECT_EQ(brief.find("no longer holds"), std::string::npos);
    EXPECT_EQ(brief.find("briefArgued"), std::string::npos);
    // Only what is really owed: dee owes one, abe nothing.
    EXPECT_NE(brief.find("dee: 1 reply waiting"), std::string::npos);
    EXPECT_EQ(brief.find("abe: 1 reply waiting"), std::string::npos);
    // The Debate view's list, in the match's words.
    send(as(dee_, debate_event::GO_TO_OVERVIEW));
    const std::string debateView = page(dee_);
    EXPECT_NE(debateView.find("You: 1 reply waiting for your answer (challenge it back, say it doesn't follow, or concede it)"),
              std::string::npos);
    EXPECT_EQ(debateView.find("withdraw your agreement"), std::string::npos);
}
