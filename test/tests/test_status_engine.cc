// test_status_engine.cc — the pure status function
//
// computeStatuses takes a graph and a log and returns statuses. No database,
// no server, no fixture: every case here is built inline, which is the whole
// point of keeping it pure.
//
// Scope matches the function: ASSERT, OPPOSE, CONCEDE, RETRACT producing
// COLLAPSED and STANDING. Cases for the other nine statuses belong here only
// once the moves that justify them are actually logged.

#include <gtest/gtest.h>
#include <vector>

#include "debate.pb.h"
#include "statusEngine/StatusEngine.h"

namespace {

debate::Claim claim(int id) {
    debate::Claim c;
    c.set_id(id);
    c.set_sentence("claim " + std::to_string(id));
    return c;
}

// A legacy PARENT_CHILD link: stored parent -> child, meaning child supports
// parent. Collapse therefore travels child -> parent.
debate::Relationship parentChild(int linkId, int parent, int child) {
    debate::Relationship r;
    auto* l = r.mutable_link();
    l->set_id(linkId);
    l->set_connect_from(parent);
    l->set_connect_to(child);
    l->set_link_type(debate::LinkType::PARENT_CHILD);
    return r;
}

debate::Relationship challengeLink(int linkId, int challenger, int challenged) {
    debate::Relationship r;
    auto* l = r.mutable_link();
    l->set_id(linkId);
    l->set_connect_from(challenger);
    l->set_connect_to(challenged);
    l->set_link_type(debate::LinkType::CHALLENGE);
    return r;
}

debate::Move move(int seq, debate::MoveType type, int targetClaim) {
    debate::Move m;
    m.set_seq(seq);
    m.set_type(type);
    m.set_target_type(debate::TARGET_CLAIM);
    m.set_target_id(targetClaim);
    return m;
}

debate::Status statusOf(const StatusEngine::Result& r, int claimId) {
    auto it = r.claim_status.find(claimId);
    return it == r.claim_status.end() ? debate::STATUS_UNSPECIFIED : it->second;
}

}  // namespace

TEST(StatusEngineTest, UnattackedClaimsAreStanding) {
    // The burden rule: an unattacked claim stands, bare assertion included.
    // Not "verified" -- just not yet knocked down.
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{parentChild(10, 1, 2)};
    std::vector<debate::Move> moves{move(1, debate::ASSERT, 1),
                                    move(2, debate::ASSERT, 2)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(r.claim_status.size(), 2u);
    EXPECT_EQ(statusOf(r, 1), debate::STANDING);
    EXPECT_EQ(statusOf(r, 2), debate::STANDING);
}

TEST(StatusEngineTest, ConcedeCollapsesTheClaim) {
    std::vector<debate::Claim> claims{claim(1)};
    std::vector<debate::Move> moves{move(1, debate::ASSERT, 1),
                                    move(2, debate::CONCEDE, 1)};

    auto r = StatusEngine::computeStatuses(claims, {}, moves);
    EXPECT_EQ(statusOf(r, 1), debate::COLLAPSED);
}

TEST(StatusEngineTest, RetractCollapsesTheClaim) {
    // RETRACT and CONCEDE mean different things to a reader -- "I am taking
    // this back" versus "you defeated this" -- but both remove the claim from
    // play, so both land on COLLAPSED here.
    std::vector<debate::Claim> claims{claim(1)};
    std::vector<debate::Move> moves{move(1, debate::ASSERT, 1),
                                    move(2, debate::RETRACT, 1)};

    auto r = StatusEngine::computeStatuses(claims, {}, moves);
    EXPECT_EQ(statusOf(r, 1), debate::COLLAPSED);
}

TEST(StatusEngineTest, CollapseCascadesFromChildToParent) {
    // Claim 2 is evidence offered for claim 1. Knock out the evidence and the
    // claim resting on it goes too. The stored link runs parent -> child, so
    // the cascade runs against the stored direction -- the easiest thing here
    // to get backwards.
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{parentChild(10, 1, 2)};
    std::vector<debate::Move> moves{move(1, debate::CONCEDE, 2)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(statusOf(r, 2), debate::COLLAPSED) << "the conceded claim";
    EXPECT_EQ(statusOf(r, 1), debate::COLLAPSED) << "and what rested on it";
}

TEST(StatusEngineTest, CascadeTravelsMultipleLevels) {
    // 3 supports 2 supports 1.
    std::vector<debate::Claim> claims{claim(1), claim(2), claim(3)};
    std::vector<debate::Relationship> rels{parentChild(10, 1, 2),
                                           parentChild(11, 2, 3)};
    std::vector<debate::Move> moves{move(1, debate::CONCEDE, 3)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(statusOf(r, 3), debate::COLLAPSED);
    EXPECT_EQ(statusOf(r, 2), debate::COLLAPSED);
    EXPECT_EQ(statusOf(r, 1), debate::COLLAPSED);
}

TEST(StatusEngineTest, CascadeDoesNotTravelDownwards) {
    // Conceding the parent must not take its evidence with it. The evidence
    // was never disputed and may support something else entirely.
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{parentChild(10, 1, 2)};
    std::vector<debate::Move> moves{move(1, debate::CONCEDE, 1)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(statusOf(r, 1), debate::COLLAPSED);
    EXPECT_EQ(statusOf(r, 2), debate::STANDING) << "evidence survives its conclusion";
}

TEST(StatusEngineTest, OpposeMakesTheTargetOpenNotDefeated) {
    // An attack has no mechanical success condition. It bites only when
    // someone concedes or times out. So a challenge marks its target as under
    // dispute -- it does not defeat it. Treating an unanswered OPPOSE as a
    // defeat would be the tool declaring a winner, which it must never do.
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{challengeLink(10, 2, 1)};
    std::vector<debate::Move> moves{move(1, debate::OPPOSE, 1)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(statusOf(r, 1), debate::OPEN) << "challenged, not defeated";
    EXPECT_EQ(statusOf(r, 2), debate::STANDING) << "the challenge itself stands";
}

TEST(StatusEngineTest, CollapsedOutranksOpen) {
    // A claim can be challenged AND conceded. Settled beats disputed: the
    // precedence ladder puts COLLAPSED above OPEN.
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{challengeLink(10, 2, 1)};
    std::vector<debate::Move> moves{move(1, debate::OPPOSE, 1),
                                    move(2, debate::CONCEDE, 1)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(statusOf(r, 1), debate::COLLAPSED);
}

TEST(StatusEngineTest, WithdrawnChallengeLetsTheTargetRecover) {
    // The challenger takes their challenge back. The attack stops holding the
    // target open -- you cannot leave a claim looking disputed by attacking it
    // and then walking away.
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{challengeLink(10, 2, 1)};
    std::vector<debate::Move> moves{move(1, debate::OPPOSE, 1),
                                    move(2, debate::RETRACT, 2)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(statusOf(r, 2), debate::COLLAPSED) << "the withdrawn challenge";
    EXPECT_EQ(statusOf(r, 1), debate::STANDING) << "its target recovers";
}

TEST(StatusEngineTest, OneLiveChallengeAmongSeveralKeepsTheTargetOpen) {
    // Two challengers, one withdraws. The other still holds the claim open.
    std::vector<debate::Claim> claims{claim(1), claim(2), claim(3)};
    std::vector<debate::Relationship> rels{challengeLink(10, 2, 1),
                                           challengeLink(11, 3, 1)};
    std::vector<debate::Move> moves{move(1, debate::OPPOSE, 1),
                                    move(2, debate::OPPOSE, 1),
                                    move(3, debate::RETRACT, 2)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(statusOf(r, 1), debate::OPEN);
    EXPECT_EQ(statusOf(r, 2), debate::COLLAPSED);
    EXPECT_EQ(statusOf(r, 3), debate::STANDING);
}

TEST(StatusEngineTest, CollapsedChallengeDoesNotDragDownItsTarget) {
    // A CHALLENGE link is opposition, not support, so collapse must not travel
    // along it. If it did, giving up your own challenge would destroy the
    // claim you were attacking.
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{challengeLink(10, 2, 1)};
    std::vector<debate::Move> moves{move(1, debate::CONCEDE, 2)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(statusOf(r, 2), debate::COLLAPSED) << "the challenge itself";
    EXPECT_EQ(statusOf(r, 1), debate::STANDING) << "the claim it attacked is untouched";
}

TEST(StatusEngineTest, SupportCyclesTerminate) {
    // Users can create loops, so cycles must be handled rather than assumed
    // away. 1 <- 2 <- 3 <- 1.
    std::vector<debate::Claim> claims{claim(1), claim(2), claim(3)};
    std::vector<debate::Relationship> rels{parentChild(10, 1, 2),
                                           parentChild(11, 2, 3),
                                           parentChild(12, 3, 1)};
    std::vector<debate::Move> moves{move(1, debate::CONCEDE, 1)};

    auto r = StatusEngine::computeStatuses(claims, rels, moves);
    // Everything in the loop collapses, and crucially the call returns.
    EXPECT_EQ(statusOf(r, 1), debate::COLLAPSED);
    EXPECT_EQ(statusOf(r, 2), debate::COLLAPSED);
    EXPECT_EQ(statusOf(r, 3), debate::COLLAPSED);
}

TEST(StatusEngineTest, UnsortedMovesGiveTheSameAnswer) {
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{parentChild(10, 1, 2)};

    std::vector<debate::Move> inOrder{move(1, debate::ASSERT, 2),
                                      move(2, debate::CONCEDE, 2)};
    std::vector<debate::Move> shuffled{move(2, debate::CONCEDE, 2),
                                       move(1, debate::ASSERT, 2)};

    auto a = StatusEngine::computeStatuses(claims, rels, inOrder);
    auto b = StatusEngine::computeStatuses(claims, rels, shuffled);
    EXPECT_EQ(a.claim_status, b.claim_status);
}

TEST(StatusEngineTest, IsPureAndRepeatable) {
    // Same inputs, same outputs, and the inputs are not modified.
    std::vector<debate::Claim> claims{claim(1), claim(2)};
    std::vector<debate::Relationship> rels{parentChild(10, 1, 2)};
    std::vector<debate::Move> moves{move(1, debate::CONCEDE, 2)};

    auto first = StatusEngine::computeStatuses(claims, rels, moves);
    auto second = StatusEngine::computeStatuses(claims, rels, moves);
    EXPECT_EQ(first.claim_status, second.claim_status);
    EXPECT_EQ(claims.size(), 2u);
    EXPECT_EQ(moves.size(), 1u);
}

TEST(StatusEngineTest, IgnoresStoredStatusEntirely) {
    // The old model's fields must have no influence. A claim marked
    // FALSE_CLAIM in storage but never conceded is STANDING here -- that
    // divergence is the entire reason this function exists.
    debate::Claim c = claim(1);
    c.set_status(debate::ClaimStatus::FALSE_CLAIM);
    (*c.mutable_user_statuses())["alice"] = debate::ClaimStatus::FALSE_CLAIM;

    auto r = StatusEngine::computeStatuses({c}, {}, {});
    EXPECT_EQ(statusOf(r, 1), debate::STANDING)
        << "stored status must not leak into the computed answer";
}

TEST(StatusEngineTest, HandlesTheNewHyperedgeShape) {
    // Not yet written by anything, but the function must already read it:
    // both members of the from-set support claim 3, so collapsing either
    // collapses 3.
    std::vector<debate::Claim> claims{claim(1), claim(2), claim(3)};

    debate::Relationship rel;
    rel.set_id(50);
    rel.add_from_claim_ids(1);
    rel.add_from_claim_ids(2);
    rel.set_to_claim_id(3);
    rel.set_role(debate::SUPPORTS);

    std::vector<debate::Move> moves{move(1, debate::CONCEDE, 1)};

    auto r = StatusEngine::computeStatuses(claims, {rel}, moves);
    EXPECT_EQ(statusOf(r, 1), debate::COLLAPSED);
    EXPECT_EQ(statusOf(r, 3), debate::COLLAPSED) << "the supported claim";
    EXPECT_EQ(statusOf(r, 2), debate::STANDING) << "the other member is untouched";
}

// ---------------------------------------------------------------------------
// PARITY MODE: undercuts.
//
// A relation aimed at a relation is an attack on an argument, not a claim.
// For the attacker the attacked edge carries nothing; for everyone else it is
// unchanged. Paired with the claim-attack case so the two cannot be confused.
// ---------------------------------------------------------------------------
namespace {

debate::Move moveBy(int seq, int actor, debate::MoveType type, debate::TargetType tt, int target) {
    debate::Move m;
    m.set_seq(seq);
    m.set_actor_id(actor);
    m.set_type(type);
    m.set_target_type(tt);
    m.set_target_id(target);
    return m;
}

debate::ClaimStatus legacyOf(const StatusEngine::LegacyResult& r, const std::string& user,
                             int claimId, bool* present) {
    auto u = r.by_user.find(user);
    if (u == r.by_user.end()) { *present = false; return debate::ClaimStatus::UNDETERMINED; }
    auto c = u->second.find(claimId);
    if (c == u->second.end()) { *present = false; return debate::ClaimStatus::UNDETERMINED; }
    *present = true;
    return c->second;
}

}  // namespace

TEST(StatusEngineParity, AttackingTheLinkUndercutsForTheAttackerOnly) {
    // 1 root and 2 its evidence, both alice's (actor 1); 3 is bob's (actor 2).
    std::vector<debate::Claim> claims{claim(1), claim(2), claim(3)};

    debate::Relationship support;             // [2] SUPPORTS 1
    support.set_id(10);
    support.add_from_claim_ids(2);
    support.set_to_claim_id(1);
    support.set_role(debate::SUPPORTS);
    support.set_basis("EVIDENTIAL");

    debate::Relationship undercut;            // [3] OPPOSES relation 10
    undercut.set_id(11);
    undercut.add_from_claim_ids(3);
    undercut.set_to_relation_id(10);
    undercut.set_role(debate::OPPOSES);
    undercut.set_basis("INFERENTIAL");

    std::vector<debate::Move> moves{
        moveBy(1, 1, debate::ASSERT, debate::TARGET_CLAIM, 1),
        moveBy(2, 1, debate::ASSERT, debate::TARGET_CLAIM, 2),
        moveBy(3, 2, debate::ASSERT, debate::TARGET_CLAIM, 3),
        moveBy(4, 2, debate::OPPOSE, debate::TARGET_RELATION, 10),
    };
    const std::map<int, std::string> users{{1, "alice"}, {2, "bob"}};

    const auto r = StatusEngine::computeLegacyStatuses(claims, {support, undercut}, moves, users);
    bool present = false;
    // Alice: her evidence stands, so her root is TRUE.
    EXPECT_EQ(legacyOf(r, "alice", 1, &present), debate::ClaimStatus::TRUE_CLAIM);
    EXPECT_TRUE(present);
    // Bob: the link carries nothing for him -- the root is not supported, and
    // it is not FALSE. Nothing false was asserted.
    const debate::ClaimStatus bobRoot = legacyOf(r, "bob", 1, &present);
    EXPECT_TRUE(!present || bobRoot == debate::ClaimStatus::UNDETERMINED);
    // Bob never disputed the evidence itself.
    const debate::ClaimStatus bobChild = legacyOf(r, "bob", 2, &present);
    EXPECT_TRUE(!present || bobChild != debate::ClaimStatus::FALSE_CLAIM);
}

TEST(StatusEngineParity, AttackingTheClaimStillRefutesIt) {
    // Same shape, but bob attacks claim 2 itself: the old rules apply and the
    // root collapses for him.
    std::vector<debate::Claim> claims{claim(1), claim(2), claim(3)};

    debate::Relationship support;
    support.set_id(10);
    support.add_from_claim_ids(2);
    support.set_to_claim_id(1);
    support.set_role(debate::SUPPORTS);

    debate::Relationship rebut;               // [3] OPPOSES claim 2
    rebut.set_id(11);
    rebut.add_from_claim_ids(3);
    rebut.set_to_claim_id(2);
    rebut.set_role(debate::OPPOSES);

    std::vector<debate::Move> moves{
        moveBy(1, 1, debate::ASSERT, debate::TARGET_CLAIM, 1),
        moveBy(2, 1, debate::ASSERT, debate::TARGET_CLAIM, 2),
        moveBy(3, 2, debate::ASSERT, debate::TARGET_CLAIM, 3),
        moveBy(4, 2, debate::OPPOSE, debate::TARGET_CLAIM, 2),
    };
    const std::map<int, std::string> users{{1, "alice"}, {2, "bob"}};

    const auto r = StatusEngine::computeLegacyStatuses(claims, {support, rebut}, moves, users);
    bool present = false;
    EXPECT_EQ(legacyOf(r, "bob", 2, &present), debate::ClaimStatus::FALSE_CLAIM);
    EXPECT_EQ(legacyOf(r, "bob", 1, &present), debate::ClaimStatus::FALSE_CLAIM);
    EXPECT_EQ(legacyOf(r, "alice", 1, &present), debate::ClaimStatus::TRUE_CLAIM);
}


// ---------------------------------------------------------------------------
// ACCEPT / UNACCEPT: a reader's own view, seeded and withdrawn.
// ---------------------------------------------------------------------------
TEST(StatusEngineLegacyTest, AcceptSeedsTrueForTheAcceptorAndUnacceptRemovesIt) {
    std::vector<debate::Claim> claims{claim(1)};
    const std::map<int, std::string> users{{1, "alice"}, {2, "bob"}};

    std::vector<debate::Move> moves{
        moveBy(1, 1, debate::ASSERT, debate::TARGET_CLAIM, 1),
        moveBy(2, 2, debate::ACCEPT, debate::TARGET_CLAIM, 1),
    };
    bool present = false;
    auto r = StatusEngine::computeLegacyStatuses(claims, {}, moves, users);
    EXPECT_EQ(legacyOf(r, "bob", 1, &present), debate::ClaimStatus::TRUE_CLAIM);
    EXPECT_TRUE(present);
    EXPECT_EQ(legacyOf(r, "alice", 1, &present), debate::ClaimStatus::TRUE_CLAIM);

    moves.push_back(moveBy(3, 2, debate::UNACCEPT, debate::TARGET_CLAIM, 1));
    r = StatusEngine::computeLegacyStatuses(claims, {}, moves, users);
    legacyOf(r, "bob", 1, &present);
    EXPECT_FALSE(present) << "withdrawn: bob has no entry, not a FALSE";
    EXPECT_EQ(legacyOf(r, "alice", 1, &present), debate::ClaimStatus::TRUE_CLAIM);
    EXPECT_TRUE(present);
}

// ---------------------------------------------------------------------------
// Quoted voices: someone entered in a debate holds what they said, and nothing
// is worked out for them from where their words sit.
// ---------------------------------------------------------------------------
TEST(StatusEngineLegacyTest, AQuotedVoiceHoldsOnlyWhatItSaid) {
    const int guest = 9, dream = 3, luna = 4, karl = 5;
    auto voiced = [&](int id, int voice) {
        debate::Claim c = claim(id);
        c.set_creator_id(guest);
        c.set_voice_id(voice);
        return c;
    };
    // [1] Dream's main claim, [2] Luna's challenge to it, [3] Karl's challenge
    // to Luna, [4] Dream's own words quoted in support of Luna.
    std::vector<debate::Claim> claims{voiced(1, dream), voiced(2, luna), voiced(3, karl), voiced(4, dream)};

    debate::Relationship againstOne;
    againstOne.set_id(10);
    againstOne.add_from_claim_ids(2);
    againstOne.set_to_claim_id(1);
    againstOne.set_role(debate::OPPOSES);
    debate::Relationship againstTwo;
    againstTwo.set_id(11);
    againstTwo.add_from_claim_ids(3);
    againstTwo.set_to_claim_id(2);
    againstTwo.set_role(debate::OPPOSES);
    debate::Relationship forTwo;
    forTwo.set_id(12);
    forTwo.add_from_claim_ids(4);
    forTwo.set_to_claim_id(2);
    forTwo.set_role(debate::SUPPORTS);

    auto oppose = [&](int seq, int target, int voice) {
        debate::Move m = moveBy(seq, guest, debate::OPPOSE, debate::TARGET_CLAIM, target);
        m.set_payload("{\"voice_id\":" + std::to_string(voice) + "}");
        return m;
    };
    std::vector<debate::Move> moves{
        moveBy(1, guest, debate::ASSERT, debate::TARGET_CLAIM, 1),
        moveBy(2, guest, debate::ASSERT, debate::TARGET_CLAIM, 2),
        oppose(3, 1, luna),
        moveBy(4, guest, debate::ASSERT, debate::TARGET_CLAIM, 3),
        oppose(5, 2, karl),
        moveBy(6, guest, debate::ASSERT, debate::TARGET_CLAIM, 4),
    };
    const std::map<int, std::string> users{{guest, "guest"}, {dream, "Dream"}, {luna, "Luna"}, {karl, "Karl"}};

    bool present = false;
    const auto r = StatusEngine::computeLegacyStatuses(claims, {againstOne, againstTwo, forTwo}, moves, users);
    EXPECT_EQ(legacyOf(r, "Karl", 3, &present), debate::ClaimStatus::TRUE_CLAIM);
    EXPECT_EQ(legacyOf(r, "Karl", 2, &present), debate::ClaimStatus::FALSE_CLAIM);
    legacyOf(r, "Karl", 1, &present);
    EXPECT_FALSE(present) << "answering Luna doesn't put Karl on Dream's side";

    EXPECT_EQ(legacyOf(r, "Dream", 1, &present), debate::ClaimStatus::TRUE_CLAIM)
        << "being quoted in support of an accusation doesn't turn Dream against himself";
    legacyOf(r, "Dream", 2, &present);
    EXPECT_FALSE(present) << "nor does it make the accusation his";
}

TEST(StatusEngineLegacyTest, AcceptOnARelationWritesNothing) {
    std::vector<debate::Claim> claims{claim(1)};
    const std::map<int, std::string> users{{1, "alice"}, {2, "bob"}};
    std::vector<debate::Move> moves{
        moveBy(1, 1, debate::ASSERT, debate::TARGET_CLAIM, 1),
        moveBy(2, 2, debate::ACCEPT, debate::TARGET_RELATION, 10),
    };
    bool present = false;
    const auto r = StatusEngine::computeLegacyStatuses(claims, {}, moves, users);
    legacyOf(r, "bob", 1, &present);
    EXPECT_FALSE(present);
}
