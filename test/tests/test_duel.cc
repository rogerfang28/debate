// test_duel.cc -- 1v1 matches.
//
//   DuelRules    utils/Duel.h on its own, with a clock we set: the lock, each
//                kind of answer, concessions at every depth, the deadline
//   DuelMatch    the same through the moderator, as the site sends it: joining,
//                stale and double presses, ordinary changes refused, the clock
//                applied on a page view, the page, and an ordinary debate left
//                exactly as it was

#include <gtest/gtest.h>

#include <cstdio>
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
#include "virtualRenderer/LayoutGenerator/pages/debatePage/DuelView/DuelView.h"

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

// Claims are numbered 101, 102, ...; their relations 1101, 1102, ...
void challenge(DuelState* s, int by, int claim, bool step = false, int64_t now = kT0) {
    ASSERT_EQ(duel::Challenge(s, by, step, claim, claim + 1000, now), "");
}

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

TEST(DuelRules, TheLockFollowsTheOpenChallengeBothWays) {
    DuelState s = started();
    EXPECT_NE(duel::ChallengeProblem(s, kDef, false, kT0), "");  // the attacker goes first
    EXPECT_NE(duel::ChallengeProblem(s, kAtt, true, kT0), "");   // the main claim has no step
    EXPECT_NE(duel::ConcedeProblem(s, kAtt, kT0), "");           // nothing to concede to
    challenge(&s, kAtt, 101);
    // Now the defender, and only the defender, has to answer.
    EXPECT_EQ(s.turn_user_id(), kDef);
    EXPECT_NE(duel::ChallengeProblem(s, kAtt, false, kT0), "");
    EXPECT_NE(duel::StopProblem(s, kAtt, kT0), "");
    EXPECT_NE(duel::ChallengeProblem(s, 3, false, kT0), "");
    challenge(&s, kDef, 102);
    // Challenged back, the attacker is held the same way.
    EXPECT_EQ(s.turn_user_id(), kAtt);
    EXPECT_EQ(s.open_claim_id(), 102);
    EXPECT_NE(duel::ChallengeProblem(s, kDef, false, kT0), "");
    EXPECT_NE(duel::StopProblem(s, kAtt, kT0), "");  // can't walk off with it unanswered
    EXPECT_EQ(s.turns(1).target_claim_id(), 101);
}

TEST(DuelRules, ConcedingTheMainClaimEndsIt) {
    DuelState s = started();
    challenge(&s, kAtt, 101);
    EXPECT_EQ(duel::Concede(&s, kDef, kT0 + 5), "");
    EXPECT_EQ(s.phase(), DuelState::OVER);
    EXPECT_EQ(s.ending(), DuelState::MAIN_CLAIM_CONCEDED);
    EXPECT_EQ(s.ended_by(), kDef);
    EXPECT_EQ(duel::EndingLine(s, "Dee"), "Dee conceded the main claim.");
    EXPECT_NE(duel::ChallengeProblem(s, kAtt, false, kT0 + 6), "");
    EXPECT_FALSE(duel::Settle(&s, kT0 + 10 * k48h));
}

TEST(DuelRules, ConcedingLowerDownSettlesOnlyThatExchange) {
    DuelState s = started();
    challenge(&s, kAtt, 101);
    challenge(&s, kDef, 102);
    challenge(&s, kAtt, 103);
    // The defender gives up their reply (102): the first challenge is back.
    EXPECT_EQ(duel::Concede(&s, kDef, kT0 + 7), "");
    EXPECT_EQ(s.phase(), DuelState::ACTIVE);
    EXPECT_EQ(s.turns(3).target_claim_id(), 102);
    EXPECT_EQ(s.open_claim_id(), 101);
    EXPECT_EQ(s.turn_user_id(), kDef);
    EXPECT_EQ(s.deadline(), kT0 + 7 + k48h);
    // They answer it another way; now the attacker gives up 101 itself.
    challenge(&s, kDef, 104, false, kT0 + 8);
    EXPECT_EQ(duel::Concede(&s, kAtt, kT0 + 9), "");
    EXPECT_EQ(s.turns(5).target_claim_id(), 101);
    EXPECT_EQ(s.open_claim_id(), 0);
    EXPECT_EQ(s.turn_user_id(), kAtt);  // still on the clock: no dead end
    EXPECT_EQ(s.deadline(), kT0 + 9 + k48h);
    // A new challenge to the main claim, or an end to it.
    DuelState again = s;
    challenge(&again, kAtt, 105, false, kT0 + 10);
    EXPECT_EQ(again.turns(6).target_claim_id(), kMain);
    EXPECT_EQ(duel::Stop(&s, kAtt, kT0 + 10), "");
    EXPECT_EQ(s.ending(), DuelState::NO_FURTHER_CHALLENGE);
    EXPECT_EQ(duel::EndingLine(s, "Abe"), "Abe has no further challenge.");
}

TEST(DuelRules, ConcedingAStepKeepsTheClaim) {
    DuelState s = started();
    challenge(&s, kAtt, 101);
    challenge(&s, kDef, 102, /*step=*/true);
    EXPECT_EQ(s.turns(1).kind(), DuelTurn::CHALLENGE_STEP);
    EXPECT_EQ(duel::Concede(&s, kAtt, kT0), "");
    EXPECT_TRUE(s.turns(2).on_step());
    EXPECT_EQ(s.turns(2).target_claim_id(), 101);
    EXPECT_EQ(s.open_claim_id(), 0);
    EXPECT_EQ(s.turn_user_id(), kAtt);
}

TEST(DuelRules, TheClockRunsOutOnWhoeverHasToMove) {
    DuelState s = started();
    challenge(&s, kAtt, 101);
    DuelState late = s;
    EXPECT_FALSE(duel::Settle(&s, kT0 + k48h - 1));
    EXPECT_TRUE(duel::Settle(&late, kT0 + k48h));
    EXPECT_EQ(late.phase(), DuelState::OVER);
    EXPECT_EQ(late.ending(), DuelState::DID_NOT_ANSWER);
    EXPECT_EQ(late.ended_by(), kDef);
    EXPECT_EQ(late.turns(1).kind(), DuelTurn::NO_ANSWER);  // not a CONCEDE
    EXPECT_EQ(duel::EndingLine(late, "Dee"), "Dee didn't answer in time.");
    EXPECT_FALSE(duel::Settle(&late, kT0 + 2 * k48h));  // once
    // A late answer is refused even before anything has settled the match.
    EXPECT_NE(duel::Challenge(&s, kDef, false, 102, 1102, kT0 + k48h), "");
    EXPECT_NE(duel::Concede(&s, kDef, kT0 + k48h), "");
    EXPECT_EQ(s.turns_size(), 1);
    // The attacker's first move is on the clock too.
    DuelState silent = started();
    EXPECT_TRUE(duel::Settle(&silent, kT0 + k48h));
    EXPECT_EQ(silent.ended_by(), kAtt);
}

TEST(DuelRules, SomebodyCanAlwaysMove) {
    // Every state reachable in eight turns: the player to move always has a
    // legal move, and there is always exactly one of them while it is on.
    int seen = 0;
    auto walk = [&](auto&& self, const DuelState& s, int depth) -> void {
        ++seen;
        if (s.phase() == DuelState::OVER) {
            EXPECT_EQ(s.turn_user_id(), 0);
            return;
        }
        const int who = s.turn_user_id();
        ASSERT_TRUE(duel::IsPlayer(s, who));
        ASSERT_GT(s.deadline(), 0);
        ASSERT_EQ(duel::ChallengeProblem(s, who, false, kT0), "");
        ASSERT_NE(duel::ChallengeProblem(s, duel::OpponentOf(s, who), false, kT0), "");
        // The player to move is never answering their own claim.
        if (s.open_claim_id() > 0) ASSERT_NE(duel::OpenChallenge(s)->actor_id(), who);
        else ASSERT_EQ(who, kAtt);
        if (depth == 0) return;
        for (const int move : {0, 1, 2, 3}) {
            DuelState next = s;
            const int id = 200 + next.turns_size();
            const std::string problem =
                move == 0 ? duel::Challenge(&next, who, false, id, id + 1000, kT0)
                : move == 1 ? duel::Challenge(&next, who, true, id, id + 1000, kT0)
                : move == 2 ? duel::Concede(&next, who, kT0) : duel::Stop(&next, who, kT0);
            if (problem.empty()) self(self, next, depth - 1);
        }
    };
    walk(walk, started(), 8);
    EXPECT_GT(seen, 1000);
}

TEST(DuelRules, TimeLeftReadsPlainly) {
    EXPECT_EQ(duel::TimeLeft(k48h), "48 hours");
    EXPECT_EQ(duel::TimeLeft(k48h - 1), "47 hours");
    EXPECT_EQ(duel::TimeLeft(3 * 3600 + 20 * 60), "3 hours 20 minutes");
    EXPECT_EQ(duel::TimeLeft(60), "1 minute");
    EXPECT_EQ(duel::TimeLeft(5), "less than a minute");
}

TEST(DuelEvents, ButtonsCarryTheTurnTheyWereDrawnFor) {
    client_message::ClientMessage m;
    auto put = [&](const std::string& id, const std::string& value) {
        auto* c = m.mutable_page_data()->add_components();
        c->set_id(id);
        c->set_value(value);
    };
    put("duelClaim_step_7_3", "It may be true but proves nothing");
    put("duelWhy_step_7_3", "because");
    put("duelInvite", "abc");
    auto send = duel_events::Parse("duelSend_step_7_3", "onClick", m);
    EXPECT_EQ(send.type(), debate_event::DUEL_CHALLENGE);
    EXPECT_TRUE(send.duel_action().on_step());
    EXPECT_EQ(send.duel_action().debate_id(), 7);
    EXPECT_EQ(send.duel_action().turn(), 3);
    EXPECT_EQ(send.duel_action().claim(), "It may be true but proves nothing");
    EXPECT_EQ(send.duel_action().description(), "because");
    EXPECT_EQ(duel_events::Parse("duelJoin_7", "onClick", m).duel_action().invite_code(), "abc");
    EXPECT_EQ(duel_events::Parse("duelPick_back_7_3", "onClick", m).duel_action().option(), "");
    EXPECT_EQ(duel_events::Parse("duelConcede_7_3", "onClick", m).type(), debate_event::DUEL_CONCEDE);
    EXPECT_EQ(duel_events::Parse("duelLink_step_7_3", "onSubmit", m).type(), debate_event::NONE);
    EXPECT_EQ(duel_events::Parse("duelSend", "onClick", m).type(), debate_event::NONE);
}

// ===========================================================================
// Through the moderator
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
    size_t claims() { return wrap().getStatementsForDebate(id_).size(); }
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
        e.mutable_duel_action()->set_turn(state().turns_size());
        return e;
    }
    void say(int userId, const std::string& words, bool step = false) {
        auto e = press(userId, debate_event::DUEL_CHALLENGE);
        e.mutable_duel_action()->set_claim(words);
        e.mutable_duel_action()->set_on_step(step);
        send(e);
    }
    void begin() {
        create();
        join(abe_, state().invite_code());
    }
    void runOutTheClock() {
        debate::Debate d = debateOf(id_);
        d.mutable_duel()->set_deadline(1);
        wrap().updateDebateProtobuf(id_, d);
    }
    static void wordsOf(const ui::Component& c, std::string* out) {
        *out += c.text() + "\n";
        for (const auto& a : c.attributes()) *out += a.second + "\n";
        for (const auto& child : c.children()) wordsOf(child, out);
    }
    // Everything the page says to `viewer`.
    std::string page(int viewer) {
        const auto res = send(as(viewer, debate_event::NONE));
        EXPECT_TRUE(res.has_duel());
        const ui::Page p = DuelView::GenerateDuelPage(res.duel(), res.collection(), res.user());
        std::string out;
        for (const auto& c : p.components()) wordsOf(c, &out);
        return out;
    }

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
    auto press = [&] {
        enter(visitor_, id_);
        join(visitor_, code);
        ASSERT_TRUE(asked());
    };
    press();
    send(as(visitor_, debate_event::CLOSE_SIGN_IN));  // Not now
    EXPECT_FALSE(asked());
    press();
    moderator_->forgetSignIn(visitor_);  // the page was closed and opened again
    EXPECT_FALSE(asked());
    press();
    enter(visitor_, plain);  // straight to an ordinary debate
    EXPECT_FALSE(asked());
    press();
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
    say(abe_, "Buses can't carry everyone");
    send(press(dee_, debate_event::DUEL_CONCEDE));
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
    say(dee_, "Out of turn");
    EXPECT_EQ(claims(), 1u);
    EXPECT_EQ(notice(dee_), "It isn't your turn.");
    say(abe_, "Buses can't carry everyone");
    say(abe_, "And another thing");  // one at a time
    EXPECT_EQ(claims(), 2u);
    say(dee_, "");
    EXPECT_EQ(notice(dee_), "Write your challenge first.");
    say(dee_, "Nobody said buses would", /*step=*/true);
    ASSERT_EQ(state().turns_size(), 2);
    // The step challenge is the ordinary one: aimed at the first challenge's
    // relation, not at its claim.
    const auto rel = wrap().getLinkById(state().turns(1).relation_id());
    EXPECT_EQ(rel.to_case(), debate::Relationship::kToRelationId);
    EXPECT_EQ(rel.to_relation_id(), state().turns(0).relation_id());

    send(press(abe_, debate_event::DUEL_CONCEDE));
    EXPECT_EQ(state().turn_user_id(), abe_);
    say(abe_, "Deliveries need cars");
    auto concede = press(dee_, debate_event::DUEL_CONCEDE);
    send(concede);
    EXPECT_EQ(state().ending(), DuelState::MAIN_CLAIM_CONCEDED);
    send(concede);  // pressed twice
    EXPECT_EQ(state().turns_size(), 5);
    const std::string over = page(abe_);
    EXPECT_NE(over.find("dee conceded the main claim."), std::string::npos);
    EXPECT_EQ(over.find("didn't answer"), std::string::npos);
    const std::vector<debate::MoveType> want = {
        debate::ASSERT, debate::ASSERT, debate::OPPOSE, debate::ASSERT, debate::OPPOSE,
        debate::CONCEDE, debate::ASSERT, debate::OPPOSE, debate::CONCEDE};
    EXPECT_EQ(moves(id_), want);
}

TEST_F(DuelMatch, ADoublePressConcedesOnce) {
    begin();
    say(abe_, "One");
    say(dee_, "Two");
    say(abe_, "Three");
    auto concede = press(dee_, debate_event::DUEL_CONCEDE);
    send(concede);
    send(concede);  // would otherwise concede the main claim too
    EXPECT_EQ(state().phase(), DuelState::ACTIVE);
    EXPECT_EQ(state().turns_size(), 4);
}

TEST_F(DuelMatch, TheClockEndsItOnTheNextLook) {
    begin();
    say(abe_, "Buses can't carry everyone");
    runOutTheClock();
    say(dee_, "Too late");
    EXPECT_EQ(claims(), 2u);
    EXPECT_EQ(state().ending(), DuelState::DID_NOT_ANSWER);
    EXPECT_EQ(state().ended_by(), dee_);
    EXPECT_EQ(moves(id_).back(), debate::TIMEOUT);
    const std::string p = page(abe_);
    EXPECT_NE(p.find("dee didn't answer in time."), std::string::npos);
    EXPECT_NE(p.find("doesn't show the claim is true or false"), std::string::npos);
    EXPECT_EQ(p.find("dee conceded"), std::string::npos);
}

TEST_F(DuelMatch, JustLookingAppliesTheClock) {
    begin();
    runOutTheClock();
    page(dee_);
    EXPECT_EQ(state().ended_by(), abe_);
}

TEST_F(DuelMatch, OrdinaryChangesAreRefusedForEverybody) {
    begin();
    say(abe_, "Buses can't carry everyone");
    const int root = state().main_claim_id();
    const int first = state().open_claim_id();
    const int link = state().turns(0).relation_id();
    const std::string before = debateOf(id_).SerializeAsString();
    const size_t movesBefore = moves(id_).size();
    enter(eve_, id_);
    for (const int who : {dee_, abe_, eve_}) {
        auto select = as(who, debate_event::SELECT_CLAIM);
        select.mutable_select_claim()->set_claim_id(who == abe_ ? first : root);
        send(select);
        auto add = as(who, debate_event::ADD_CHILD_CLAIM);
        add.mutable_add_child_claim()->set_claim("Snuck in");
        send(add);
        auto oppose = as(who, debate_event::SUBMIT_CHALLENGE_CLAIM);
        oppose.mutable_submit_challenge_claim()->set_challenge_sentence("Snuck in");
        send(oppose);
        auto edit = as(who, debate_event::SUBMIT_EDIT_CLAIM);
        edit.mutable_submit_edit_claim()->set_new_claim("Rewritten");
        send(edit);
        send(as(who, debate_event::DELETE_CURRENT_STATEMENT));
        auto unlink = as(who, debate_event::DELETE_LINK);
        unlink.mutable_delete_link()->set_link_id(link);
        send(unlink);
        auto concede = as(who, debate_event::CONCEDE_CHALLENGE);
        concede.mutable_concede_challenge()->set_challenge_link_id(link);
        send(concede);
        auto agree = as(who, debate_event::ENDORSE_CLAIM);
        agree.mutable_endorse_claim()->set_claim_id(first);
        send(agree);
        auto leave = as(who, debate_event::LEAVE_DEBATE);
        leave.mutable_leave_debate()->set_debate_id(id_);
        send(leave);
        auto remove = as(who, debate_event::DELETE_DEBATE);
        remove.mutable_delete_debate()->set_debate_id(id_);
        send(remove);
    }
    send(as(dee_, debate_event::CLEAR_DEBATES));
    // From the home page, naming a claim in the match.
    send(as(eve_, debate_event::GO_HOME));
    auto agree = as(eve_, debate_event::ENDORSE_CLAIM);
    agree.mutable_endorse_claim()->set_claim_id(first);
    send(agree);

    EXPECT_EQ(debateOf(id_).SerializeAsString(), before);
    EXPECT_EQ(claims(), 2u);
    EXPECT_EQ(moves(id_).size(), movesBefore);
    EXPECT_EQ(wrap().getClaimById(first).sentence(), "Buses can't carry everyone");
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
        auto select = as(who, debate_event::SELECT_CLAIM);
        select.mutable_select_claim()->set_claim_id(target);
        send(select);
        auto c = as(who, debate_event::SUBMIT_CHALLENGE_CLAIM);
        c.mutable_submit_challenge_claim()->set_challenge_sentence(words);
        send(c);
        return wrap().getUserProtobuf(who).engagement().debating_info().current_claim().id();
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
    auto select = as(dee_, debate_event::SELECT_CLAIM);
    select.mutable_select_claim()->set_claim_id(root);
    send(select);
    auto add = as(dee_, debate_event::ADD_CHILD_CLAIM);
    add.mutable_add_child_claim()->set_claim("Shift workers need them");
    send(add);
    auto agree = as(eve_, debate_event::ENDORSE_CLAIM);
    agree.mutable_endorse_claim()->set_claim_id(one);
    const auto res = send(agree);
    EXPECT_FALSE(res.has_duel());
    EXPECT_EQ(wrap().getStatementsForDebate(plain).size(), 5u);
    const std::vector<debate::MoveType> want = {
        debate::ASSERT, debate::ASSERT, debate::OPPOSE, debate::ASSERT, debate::OPPOSE, debate::ASSERT,
        debate::OPPOSE, debate::ASSERT, debate::ASSERT, debate::ACCEPT};
    EXPECT_EQ(moves(plain), want);
    // A match's presses do nothing to it.
    auto stray = as(abe_, debate_event::DUEL_CONCEDE);
    stray.mutable_duel_action()->set_debate_id(plain);
    send(stray);
    EXPECT_FALSE(debateOf(plain).has_duel());
    EXPECT_EQ(moves(plain).size(), want.size());
    auto remove = as(dee_, debate_event::DELETE_DEBATE);
    remove.mutable_delete_debate()->set_debate_id(plain);
    send(remove);
    EXPECT_EQ(debateOf(plain).id(), 0);
}
