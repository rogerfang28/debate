// test_brief_focus.cc -- the Brief's focus view and its state-of-play lines:
// a branch read as a small debate (Branch.h), how much of it unfolds, and who
// the reader is told has not replied (DebateBrief LastWord).

#include <gtest/gtest.h>

#include <map>
#include <string>
#include <vector>

#include "collection.pb.h"
#include "debate.pb.h"
#include "utils/Branch.h"
#include "utils/DebateBrief.h"

namespace {

// A collection built by hand. Claim ids are their own voice ids, so each
// claim's voice is "u<id>" unless named.
class Builder {
public:
    int claim(int id, const std::string& sentence, int voice) {
        debate::Claim& c = (*col.mutable_claims_by_id())[id];
        c.set_id(id);
        c.set_sentence(sentence);
        c.set_voice_id(voice);
        c.set_creator_id(voice);
        return id;
    }
    // `from` offered for (or, if against, against) `to`.
    int link(int from, int to, bool against) {
        const int id = nextRel++;
        debate::Relationship& r = (*col.mutable_links_by_id())[id];
        r.set_id(id);
        r.add_from_claim_ids(from);
        r.set_to_claim_id(to);
        r.set_role(against ? debate::OPPOSES : debate::SUPPORTS);
        r.set_basis("EVIDENTIAL");
        return id;
    }
    // A claim held false by someone, as a status.
    void says(int claimId, const std::string& who, debate::ClaimStatus status) {
        (*(*col.mutable_claims_by_id())[claimId].mutable_user_statuses())[who] = status;
    }
    debate::Collection col;

private:
    int nextRel = 100;
};

const std::map<int, std::string> kNames = {
    {1, "Ian Plimer"}, {2, "George Monbiot"}, {3, "Terry Gerlach"}, {4, "Someone Else"}};
std::string nameOf(int id) {
    auto it = kNames.find(id);
    return it == kNames.end() ? "u" + std::to_string(id) : it->second;
}

// The volcano exchange: Plimer's claim, Monbiot challenges it, Plimer
// replies, Gerlach answers Plimer's reply.
debate::Collection volcano() {
    Builder b;
    b.claim(10, "Volcanoes put out more CO2 than people.", 1);
    b.claim(11, "People put out 130 times more.", 2);
    b.claim(12, "Those leave out undersea volcanoes.", 1);
    b.claim(13, "Even counting those, people put out more.", 3);
    b.link(11, 10, true);
    b.link(12, 11, true);
    b.link(13, 12, true);
    return b.col;
}

}  // namespace

// Only the voice whose claim the last reply answers is waiting. Monbiot's
// point was defended for him by Gerlach, so he is not.
TEST(BriefLastWordTest, OnlyTheVoiceTheLastReplyAnswersIsWaiting) {
    const DebateBrief::Facts facts = DebateBrief::Compute(volcano(), nameOf);
    ASSERT_EQ(facts.lastWords.size(), 1u);
    const DebateBrief::LastWord& w = facts.lastWords.front();
    EXPECT_EQ(w.claimId, 13);
    EXPECT_EQ(w.who, "Terry Gerlach");
    EXPECT_EQ(w.answers, "Ian Plimer");
    EXPECT_EQ(w.state, DebateBrief::LastWord::State::Waiting);
    ASSERT_EQ(facts.sites.size(), 1u);
    EXPECT_EQ(facts.sites.front().waitingOn, "Ian Plimer");
    // The underlying rule is unchanged: every holder answers in their own name.
    EXPECT_TRUE(facts.openByHolder.count("George Monbiot")) << "the holder rule still counts Monbiot";
}

// Plimer answers the reason under Monbiot's reply instead of the reply: still
// waiting, but marked, and the list says where his answer is. Someone else's
// answer down there does not count as his.
TEST(BriefLastWordTest, AReplyFurtherDownIsMarked) {
    for (int voice : {1, 4}) {
        Builder b;
        b.claim(10, "Volcanoes put out more CO2 than people.", 1);
        b.claim(11, "People put out 130 times more.", 2);
        b.claim(12, "The surveys counted them.", 2);
        b.claim(13, "The surveys left out the sea floor.", voice);
        b.link(11, 10, true);
        b.link(12, 11, false);
        b.link(13, 12, true);
        const DebateBrief::Facts facts = DebateBrief::Compute(b.col, nameOf);
        const bool his = voice == 1;
        ASSERT_EQ(facts.lastWords.size(), 2u);
        EXPECT_EQ(facts.lastWords.front().claimId, 11);
        EXPECT_EQ(facts.lastWords.front().state, DebateBrief::LastWord::State::Waiting);
        EXPECT_EQ(facts.lastWords.front().repliedBelow, his);
        EXPECT_FALSE(facts.lastWords.back().repliedBelow);
        for (const DebateBrief::Site& s : facts.sites) EXPECT_EQ(s.repliedBelow, his && s.id == 10) << s.id;
        EXPECT_EQ(DebateBrief::WaitingOn(facts, "").at("Ian Plimer"), std::vector<int>{11});
        EXPECT_EQ(DebateBrief::WaitingNote(facts, "Ian Plimer", 11).empty(), !his);
    }
}

TEST(BriefLastWordTest, AConcessionEndsTheLine) {
    debate::Collection col = volcano();
    // Plimer gives up his reply to Gerlach: holds Gerlach's claim true and his own false.
    (*(*col.mutable_claims_by_id())[13].mutable_user_statuses())["Ian Plimer"] = debate::TRUE_CLAIM;
    (*(*col.mutable_claims_by_id())[12].mutable_user_statuses())["Ian Plimer"] = debate::FALSE_CLAIM;
    const DebateBrief::Facts facts = DebateBrief::Compute(col, nameOf);
    ASSERT_EQ(facts.lastWords.size(), 1u);
    EXPECT_EQ(facts.lastWords.front().state, DebateBrief::LastWord::State::Conceded);
    EXPECT_EQ(facts.sites.front().waitingOn, "");
}

TEST(BriefFocusTest, ALeafOpensInsideItsParent) {
    const branch::Tree tree = branch::TreeOf(volcano());
    const branch::FocusPick reply = branch::PickFocus(tree, 12);
    EXPECT_EQ(reply.top, 12) << "something is under it";
    EXPECT_EQ(reply.highlight, 0);
    const branch::FocusPick leaf = branch::PickFocus(tree, 13);
    EXPECT_EQ(leaf.top, 12) << "nothing under Gerlach's claim: open its parent";
    EXPECT_EQ(leaf.highlight, 13);
    EXPECT_EQ(branch::PickFocus(tree, 0).top, 0);
    EXPECT_EQ(branch::PickFocus(tree, 777).top, 0) << "no such claim";
}

TEST(BriefFocusTest, ThePathRunsFromTheTopDown) {
    const branch::Tree tree = branch::TreeOf(volcano());
    EXPECT_EQ(branch::PathTo(tree, 13), (std::vector<int>{10, 11, 12, 13}));
    EXPECT_EQ(branch::PathTo(tree, 10), (std::vector<int>{10}));
}

// A branch is computed as if its top were the main claim, from a copy that
// leaves out everything above it.
TEST(BriefFocusTest, ABranchIsItsOwnSmallDebate) {
    const debate::Collection branch11 = branch::BranchOf(volcano(), 11);
    EXPECT_EQ(branch11.claims_by_id().size(), 3u);
    EXPECT_FALSE(branch11.claims_by_id().count(10));
    EXPECT_EQ(branch11.links_by_id().size(), 2u) << "the challenge to the topic is cut";
    const DebateBrief::Facts facts = DebateBrief::Compute(branch11, nameOf, 11);
    EXPECT_EQ(facts.rootClaimId, 11);
    EXPECT_EQ(facts.rootHolder, "George Monbiot");
    ASSERT_EQ(facts.lastWords.size(), 1u);
    EXPECT_EQ(facts.lastWords.front().answers, "Ian Plimer");
}

// The unfolding rule: direct replies always; down each for as long as it is
// one line; fold where it branches or past the cap.
TEST(BriefFocusTest, OneLineUnfoldsAllTheWay) {
    const branch::Tree tree = branch::TreeOf(volcano());
    const std::vector<branch::Row> rows = branch::Unfold(tree, 10, 10, false);
    ASSERT_EQ(rows.size(), 3u);
    EXPECT_EQ(rows[0].step.claimId, 11);
    EXPECT_EQ(rows[0].depth, 1);
    EXPECT_EQ(rows[2].step.claimId, 13);
    EXPECT_EQ(rows[2].depth, 3);
    for (const branch::Row& r : rows) EXPECT_EQ(r.folded, 0);
}

TEST(BriefFocusTest, ItFoldsWhereTheExchangeBranches) {
    Builder b;
    b.claim(1, "Top", 1);
    b.claim(2, "Reply", 2);
    b.claim(3, "First answer", 3);
    b.claim(4, "Second answer", 4);
    b.claim(5, "Under the first", 2);
    b.link(2, 1, true);
    b.link(3, 2, true);
    b.link(4, 2, true);
    b.link(5, 3, true);
    const branch::Tree tree = branch::TreeOf(b.col);
    const std::vector<branch::Row> rows = branch::Unfold(tree, 1, 10, false);
    ASSERT_EQ(rows.size(), 1u) << "the reply branches, so it stops there";
    EXPECT_EQ(rows[0].step.claimId, 2);
    EXPECT_EQ(rows[0].folded, 3);

    const std::vector<branch::Row> all = branch::Unfold(tree, 1, 10, true);
    ASSERT_EQ(all.size(), 4u) << "everything, in reading order";
    EXPECT_EQ(all[1].step.claimId, 3);
    EXPECT_EQ(all[2].step.claimId, 5);
    EXPECT_EQ(all[2].depth, 3);
    EXPECT_EQ(all[3].step.claimId, 4);
}

TEST(BriefFocusTest, TheCapFoldsALongLineButNeverADirectReply) {
    Builder b;
    b.claim(1, "Top", 1);
    for (int i = 2; i <= 6; ++i) b.claim(i, "Direct " + std::to_string(i), i);
    for (int i = 2; i <= 6; ++i) b.link(i, 1, true);
    // One long line under claim 2.
    for (int i = 20; i <= 25; ++i) b.claim(i, "Line " + std::to_string(i), i);
    b.link(20, 2, true);
    for (int i = 21; i <= 25; ++i) b.link(i, i - 1, true);
    const branch::Tree tree = branch::TreeOf(b.col);

    const std::vector<branch::Row> capped = branch::Unfold(tree, 1, 7, false);
    int direct = 0;
    for (const branch::Row& r : capped) direct += r.depth == 1 ? 1 : 0;
    EXPECT_EQ(direct, 5) << "every direct reply is shown";
    EXPECT_EQ(capped.size(), 7u) << "two more from the line, then the cap";
    const branch::Row& last = capped[2];
    EXPECT_EQ(last.step.claimId, 21);
    EXPECT_EQ(last.folded, 4) << "22 to 25 are folded";

    const std::vector<branch::Row> tiny = branch::Unfold(tree, 1, 2, false);
    EXPECT_EQ(tiny.size(), 5u) << "a cap below the direct replies still shows them all";
}

// The map opens a claim by adding what the focus Brief's rule shows under it,
// so the two unfold alike.
TEST(BriefFocusTest, TheMapOpensAClaimByTheBriefsRule) {
    Builder b;
    b.claim(1, "Top", 1);
    b.claim(2, "Reply", 2);
    b.claim(3, "First answer", 3);
    b.claim(4, "Second answer", 4);
    b.claim(5, "Under the first", 2);
    b.link(2, 1, true);
    b.link(3, 2, true);
    b.link(4, 2, true);
    b.link(5, 3, true);
    const branch::Tree tree = branch::TreeOf(b.col);
    const std::map<int, std::vector<int>> opens = branch::OpensOf(tree, 10);
    EXPECT_EQ(opens.at(1), std::vector<int>({2})) << "it branches under the reply, so that is folded";
    EXPECT_EQ(opens.at(2), std::vector<int>({3, 5, 4})) << "each answer, and the line under the first";
    EXPECT_EQ(opens.at(3), std::vector<int>({5}));
    EXPECT_EQ(opens.count(5), 0u) << "nothing under it, nothing to open";
    EXPECT_EQ(opens.count(4), 0u);

    // The same claims as the focus Brief's exchange.
    std::vector<int> brief;
    for (const branch::Row& r : branch::Unfold(tree, 2, 10, false)) brief.push_back(r.step.claimId);
    EXPECT_EQ(opens.at(2), brief);
}

// The volcano exchange is one line, so opening its top claim opens it all.
TEST(BriefFocusTest, ASingleLineOpensFully) {
    const branch::Tree tree = branch::TreeOf(volcano());
    EXPECT_EQ(branch::OpensOf(tree, branch::UnfoldCap()).at(10), std::vector<int>({11, 12, 13}));
}
