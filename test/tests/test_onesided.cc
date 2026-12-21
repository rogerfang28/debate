// test_onesided.cc -- where the record runs one way (OneSided.h): which parts
// are one-sided, contested or merely the last word; the deciding reply; the
// three signals; and the wording, which states the record, never a verdict.

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <string>
#include <vector>

#include "collection.pb.h"
#include "debate.pb.h"
#include "utils/Branch.h"
#include "utils/OneSided.h"
#include "utils/BriefLayout.h"
#include "utils/ClaimState.h"

namespace {

// A collection built by hand. A claim's voice is its voice id's name.
class Builder {
public:
    int claim(int id, int voice, const std::string& camp, const std::string& kind = "",
              const std::string& excerpt = "", const std::string& description = "") {
        debate::Claim& c = (*col.mutable_claims_by_id())[id];
        c.set_id(id);
        c.set_sentence("claim " + std::to_string(id));
        c.set_voice_id(voice);
        c.set_creator_id(voice);
        c.set_voice_camp(camp);
        c.set_description(description);
        debate::Source* s = c.add_sources();
        s->set_url("https://example.org/" + std::to_string(id));
        s->set_excerpt(excerpt);
        s->set_kind(kind);
        return id;
    }
    // `from` offered for `to`, or against it.
    int link(int from, int to, bool against, const std::string& basis = "EVIDENTIAL") {
        const int id = nextRel++;
        debate::Relationship& r = (*col.mutable_links_by_id())[id];
        r.set_id(id);
        r.add_from_claim_ids(from);
        r.set_to_claim_id(to);
        r.set_role(against ? debate::OPPOSES : debate::SUPPORTS);
        r.set_basis(basis);
        return id;
    }
    debate::Collection col;

private:
    int nextRel = 100;
};

enum Voice { Berry = 1, Cawley = 2, Singer = 3, Ipcc = 4, Plimer = 5, Monbiot = 6, Gerlach = 7, Other = 8 };
std::string nameOf(int id) {
    static const std::map<int, std::string> names = {
        {Berry, "Edwin Berry"}, {Cawley, "Gavin Cawley"}, {Singer, "S. Fred Singer"}, {Ipcc, "IPCC"},
        {Plimer, "Ian Plimer"}, {Monbiot, "George Monbiot"}, {Gerlach, "Terry Gerlach"}, {Other, "Someone Else"}};
    auto it = names.find(id);
    return it == names.end() ? "u" + std::to_string(id) : it->second;
}

// Debate 94's shape: Berry's claim and his fact; Cawley answers with figures
// from his paper; the IPCC's numbers and Singer's restatement back Cawley;
// Berry answers; Cawley answers that, and nobody has replied since.
debate::Collection flows() {
    Builder b;
    b.claim(10, Berry, "skeptic");
    b.claim(11, Berry, "skeptic");
    b.claim(12, Cawley, "mainstream", "paper", "6.4 GtC versus 112.2 GtC");
    b.claim(13, Ipcc, "mainstream", "assessment", "46% accumulated in the atmosphere");
    b.claim(14, Singer, "skeptic", "", "they ignore the natural sinks");
    b.claim(15, Berry, "skeptic");
    b.claim(16, Cawley, "mainstream", "paper", "this is observed not to be the case",
            "Cawley again. No reply from Berry to this point was found; searched: his 2019 paper.");
    b.link(11, 10, false);
    b.link(12, 10, true, "INFERENTIAL");
    b.link(13, 12, false);
    b.link(14, 12, false, "AGREES");
    b.link(15, 12, true, "INFERENTIAL");
    b.link(16, 15, true, "INFERENTIAL");
    return b.col;
}

std::map<int, onesided::Part> partsOf(const debate::Collection& c, std::vector<onesided::Concession> k = {}) {
    return onesided::FindParts(c, k, nameOf);
}

void expectNoVerdictWords(const std::string& words) {
    std::string low = words;
    std::transform(low.begin(), low.end(), low.begin(), [](unsigned char ch) { return std::tolower(ch); });
    for (const char* banned : {"debunk", "wrong", "settled", "myth", "wins", "won", "false", "true", "right"}) {
        EXPECT_EQ(low.find(banned), std::string::npos) << banned << " in: " << words;
    }
}

}  // namespace

// Every waiting reply is against Berry; Singer, a skeptic like Berry, says the
// same as Cawley's answer, and Cawley's own figures are checkable.
TEST(OneSidedTest, FlowsIsOneSidedAgainstTheClaimAndAgreedAcrossSides) {
    const auto parts = partsOf(flows());
    ASSERT_TRUE(parts.count(10));
    const onesided::Part& p = parts.at(10);
    EXPECT_EQ(p.state, onesided::State::OneSided);
    EXPECT_TRUE(p.againstTop);
    EXPECT_EQ(p.signal, onesided::Signal::Agreed);
    EXPECT_TRUE(p.agreed);
    EXPECT_EQ(p.agreedId, 14);
    EXPECT_TRUE(p.checkable);
    EXPECT_EQ(p.checkableId, 12);
    EXPECT_EQ(p.waitingAgainst, 1);
    EXPECT_EQ(p.waitingFor, 0);
}

// The deciding reply is the one aimed most directly at the claim (Cawley's
// first answer), not the last reply in time; the last one is recorded apart.
TEST(OneSidedTest, TheDecidingReplyIsTheMostDirectNotTheLatest) {
    const onesided::Part p = partsOf(flows()).at(10);
    EXPECT_EQ(p.decidingId, 12);
    EXPECT_EQ(p.lastId, 16);
    EXPECT_EQ(p.waitingOn, "Edwin Berry");
    EXPECT_EQ(p.waitingLine(), "Edwin Berry has not replied to the last answer");
}

// Berry answers a reason given for Cawley's reply, not the reply itself: the
// reader is told he has not replied DIRECTLY. Nothing else about the part moves.
TEST(OneSidedTest, AReplyFurtherDownIsNotNoReply) {
    Builder b;
    b.claim(10, Berry, "skeptic");
    b.claim(12, Cawley, "mainstream", "paper", "6.4 GtC versus 112.2 GtC");
    b.claim(13, Cawley, "mainstream", "paper", "a sink");
    b.link(12, 10, true, "INFERENTIAL");
    b.link(13, 12, false);
    const onesided::Part none = partsOf(b.col).at(10);
    EXPECT_FALSE(none.repliedBelow);
    EXPECT_EQ(none.waitingLine(), "Edwin Berry has not replied");

    b.claim(15, Berry, "skeptic");
    b.claim(16, Plimer, "skeptic");
    b.link(15, 13, true, "INFERENTIAL");
    b.link(16, 15, true, "INFERENTIAL");
    const onesided::Part p = partsOf(b.col).at(10);
    EXPECT_EQ(p.decidingId, 12);
    EXPECT_EQ(p.lastId, 12);
    EXPECT_TRUE(p.repliedBelow);
    EXPECT_EQ(p.waitingLine(), "Edwin Berry has not replied directly");
    EXPECT_NE(onesided::Reason(p).find("Edwin Berry has not replied directly."), std::string::npos) << onesided::Reason(p);
}

// What was searched is the record's own sentence, quoted.
TEST(OneSidedTest, WhatWasSearchedIsTheRecordsOwnSentence) {
    const onesided::Part p = partsOf(flows()).at(10);
    EXPECT_EQ(p.searched, "No reply from Berry to this point was found; searched: his 2019 paper.");
    EXPECT_NE(onesided::Reason(p).find("The record says: No reply from Berry"), std::string::npos)
        << onesided::Reason(p);
}

// A note about someone else not replying is not borrowed.
TEST(OneSidedTest, ASearchNoteAboutSomeoneElseIsNotUsed) {
    EXPECT_EQ(onesided::detail::SearchedSentence("No reply from Lockwood or Frohlich was found.", "Henrik Svensmark"), "");
    EXPECT_EQ(onesided::detail::SearchedSentence("No skeptic reply was found.", "Heinz Hug"), "No skeptic reply was found.");
    EXPECT_EQ(onesided::detail::SearchedSentence("Nothing here.", "Heinz Hug"), "");
}

// Replies waiting on both sides: contested, and no deciding reply.
TEST(OneSidedTest, RepliesWaitingOnBothSidesAreContested) {
    Builder b;
    b.claim(10, Plimer, "skeptic");
    b.claim(11, Monbiot, "mainstream", "paper", "130 times");
    b.claim(12, Plimer, "skeptic");
    b.claim(13, Gerlach, "mainstream", "paper", "130 times more");
    b.link(11, 10, true);
    b.link(12, 10, false);
    b.link(13, 10, true);
    b.claim(14, Plimer, "skeptic");
    b.link(14, 13, true);
    const onesided::Part p = partsOf(b.col).at(10);
    EXPECT_EQ(p.state, onesided::State::Contested);
    EXPECT_EQ(p.decidingId, 0);
    EXPECT_EQ(p.label(), "Argued on both sides");
}

// One side has the last word but nothing more: not one-sided.
TEST(OneSidedTest, TheLastWordAloneIsNotOneSided) {
    Builder b;
    b.claim(10, Plimer, "skeptic");
    b.claim(11, Monbiot, "mainstream", "", "about 130 times");  // a TV debate, not a paper
    b.link(11, 10, true, "AUTHORITY");
    const onesided::Part p = partsOf(b.col).at(10);
    EXPECT_EQ(p.state, onesided::State::LastWordOnly);
    EXPECT_EQ(p.decidingId, 11);
}

// A figure is a number that is more than a year.
TEST(OneSidedTest, AFigureIsMoreThanAYear) {
    using onesided::detail::HasFigure;
    EXPECT_FALSE(HasFigure("leave out 1998 and the years 1999-2008 show warming"));
    EXPECT_FALSE(HasFigure("in the 1970s"));
    EXPECT_TRUE(HasFigure("about 130 times"));
    EXPECT_TRUE(HasFigure("46% accumulated"));
    EXPECT_TRUE(HasFigure("0.2 watts"));
    EXPECT_TRUE(HasFigure("7 pointed to cooling and 44 to warming"));
}

// A number that is part of a name (CO2, a paper called S20, the IPCC's AR6) is
// not a figure.
TEST(OneSidedTest, ANameWithANumberInItIsNotAFigure) {
    using onesided::detail::HasFigure;
    EXPECT_FALSE(HasFigure("L22 did not omit any structural uncertainties that were included in S20."));
    EXPECT_FALSE(HasFigure("CO2 is a greenhouse gas, as AR6 and CMIP6 models show"));
    EXPECT_TRUE(HasFigure("the multiplier for CO2 was 0.86"));
    EXPECT_TRUE(HasFigure("S20 put it at 3.1 K"));
}

// A paper's words with no figure in them aren't "checkable".
TEST(OneSidedTest, APaperWithoutAFigureIsNotCheckable) {
    Builder b;
    b.claim(10, Plimer, "skeptic");
    b.claim(11, Monbiot, "mainstream", "paper", "volcanoes put out far less, as measured since 1980");
    b.link(11, 10, true);
    EXPECT_EQ(partsOf(b.col).at(10).state, onesided::State::LastWordOnly);
}

// Agreement counts only across camps: a mainstream voice agreeing with a
// mainstream answer to a mainstream claim is not the other side agreeing.
TEST(OneSidedTest, AgreementInsideOneCampDoesNotCount) {
    Builder b;
    b.claim(10, Cawley, "mainstream");
    b.claim(11, Ipcc, "mainstream");
    b.claim(12, Other, "mainstream");
    b.link(11, 10, true);
    b.link(12, 11, false, "AGREES");
    const onesided::Part p = partsOf(b.col).at(10);
    EXPECT_FALSE(p.agreed);
    EXPECT_EQ(p.state, onesided::State::LastWordOnly);
}

// A source quoted as a reason doesn't hold the conclusion it is used for:
// the IPCC quoted in support of Plimer's answer is not the IPCC agreeing.
TEST(OneSidedTest, ASourceQuotedAsAReasonIsNotAgreement) {
    Builder b;
    b.claim(10, Ipcc, "mainstream");
    b.claim(11, Plimer, "skeptic");
    b.claim(12, Other, "mainstream");  // quoted as evidence for Plimer
    b.link(11, 10, true);
    b.link(12, 11, false, "AUTHORITY");
    EXPECT_FALSE(partsOf(b.col).at(10).agreed);
}

// A concession is the strongest signal, and the only one that says "conceded".
TEST(OneSidedTest, AConcessionIsTheStrongest) {
    Builder b;
    b.claim(10, Plimer, "skeptic");
    b.claim(11, Gerlach, "mainstream");
    const int rel = b.link(11, 10, true);
    const onesided::Part p = partsOf(b.col, {{rel, Plimer}}).at(10);
    EXPECT_EQ(p.state, onesided::State::OneSided);
    EXPECT_EQ(p.signal, onesided::Signal::Conceded);
    EXPECT_EQ(p.decidingId, 11);
    EXPECT_EQ(p.label(), "Conceded by Ian Plimer");
}

// A subdebate nobody challenged, held by both camps: agreed by both sides,
// and the other camp's restatement is what settles it.
TEST(OneSidedTest, AnUnchallengedSubdebateBothCampsHoldIsAgreed) {
    Builder b;
    b.claim(1, Other, "");
    b.claim(10, Ipcc, "mainstream");
    b.claim(11, Singer, "skeptic");
    b.link(10, 1, false, "SUBDEBATE");  // a subdebate of the group above, for it
    b.link(11, 10, false, "AGREES");
    const debate::Collection c = b.col;
    const auto parts = partsOf(c);
    ASSERT_TRUE(parts.count(10));
    const onesided::Part& p = parts.at(10);
    EXPECT_TRUE(p.subdebate);
    EXPECT_TRUE(p.bothCamps);
    EXPECT_EQ(p.decidingId, 11);
    EXPECT_EQ(p.label(), "Agreed by both sides");
    EXPECT_FALSE(parts.count(1));  // a group is not itself argued
}

// The lists: a one-sided part inside a listed one is its detail, not a second
// entry; contested parts go under "where the real argument is".
TEST(OneSidedTest, StartHereListsOnlyTheOutermostOneSidedPart) {
    const debate::Collection c = flows();
    const auto parts = partsOf(c);
    const onesided::Lists lists = onesided::ListsOf(parts, branch::TreeOf(c));
    ASSERT_EQ(lists.startHere.size(), 1u);
    EXPECT_EQ(lists.startHere.front()->claimId, 10);
    EXPECT_TRUE(lists.argued.empty());
    // Cawley's own answer is a part too (Berry replied to it), one-sided for it.
    ASSERT_TRUE(parts.count(12));
    EXPECT_FALSE(parts.at(12).againstTop);
}

// More settled first: conceded, then agreed across sides, then checkable.
TEST(OneSidedTest, StartHereIsRankedBySignal) {
    Builder b;
    b.claim(10, Plimer, "skeptic");
    b.claim(11, Monbiot, "mainstream", "paper", "130 times");  // checkable only
    b.link(11, 10, true);
    b.claim(20, Berry, "skeptic");
    b.claim(21, Cawley, "mainstream");
    b.claim(22, Singer, "skeptic");
    b.link(21, 20, true);
    b.link(22, 21, false, "AGREES");  // agreed across sides
    b.claim(30, Plimer, "skeptic");
    b.claim(31, Gerlach, "mainstream");
    const int rel = b.link(31, 30, true);  // conceded
    const debate::Collection c = b.col;
    const auto parts = partsOf(c, {{rel, Plimer}});
    const onesided::Lists lists = onesided::ListsOf(parts, branch::TreeOf(c));
    ASSERT_EQ(lists.startHere.size(), 3u);
    EXPECT_EQ(lists.startHere[0]->claimId, 30);
    EXPECT_EQ(lists.startHere[1]->claimId, 20);
    EXPECT_EQ(lists.startHere[2]->claimId, 10);
}

// Every label and reason states the record: who answered, who has not
// replied, what is agreed. Never who is right.
TEST(OneSidedTest, TheWordingIsNeverAVerdict) {
    for (const auto& [id, p] : partsOf(flows())) {
        expectNoVerdictWords(p.label());
        expectNoVerdictWords(p.waitingLine());
        expectNoVerdictWords(onesided::Reason(p));
    }
}

// Unanswered is never a loss: nothing here changes a claim's status.
TEST(OneSidedTest, NothingTouchesStatuses) {
    debate::Collection c = flows();
    const std::string before = c.SerializeAsString();
    partsOf(c);
    EXPECT_EQ(c.SerializeAsString(), before);
}

// A written conclusion reports the record: never a winner, and "agreed" or
// "settled" only where the record has a concession or cross-side agreement.
TEST(OneSidedTest, AConclusionNeverNamesAWinner) {
    using onesided::detail::ConclusionAllowed;
    const std::string plain =
        "They agree: the method.\nThey still disagree: the inputs.\nIt comes down to: step 1; Sherwood has not replied.";
    EXPECT_TRUE(ConclusionAllowed(plain, nullptr));
    for (const char* bad : {"Lewis wins on step 1.", "Sherwood got this Wrong.", "a debunked figure",
                            "That is a myth.", "Lewis won't reply.", "It is false.", "It is true.",
                            "Sherwood is right.", "the winner"}) {
        EXPECT_FALSE(ConclusionAllowed(bad, nullptr)) << bad;
    }
    // Whole words only: "Lewis rewrote" and "construe" are fine.
    EXPECT_TRUE(ConclusionAllowed("Lewis rewrote the windows of the truest-sounding construe", nullptr));
    // "Agreed" needs the record behind it.
    onesided::Part none;
    EXPECT_FALSE(ConclusionAllowed("this part is agreed by both sides", &none));
    EXPECT_FALSE(ConclusionAllowed("this part is settled", nullptr));
    onesided::Part both;
    both.bothCamps = true;
    EXPECT_TRUE(ConclusionAllowed("this part is agreed by both sides", &both));
    onesided::Part conceded;
    conceded.conceded = true;
    EXPECT_TRUE(ConclusionAllowed("settled by a concession", &conceded));
}

// The simple Brief is a switch per debate (BriefLayout.h), and ?layout=full
// always wins for the request that asked.
TEST(BriefLayoutTest, OnlyListedDebatesAndNeverWhenFullIsAsked) {
    using brief_layout::ListedIn;
    EXPECT_TRUE(ListedIn("99", 99));
    EXPECT_TRUE(ListedIn(" 98 , 99 ", 99));
    EXPECT_FALSE(ListedIn("199,9", 99));
    EXPECT_FALSE(ListedIn("", 99));
    brief_layout::fullRequested = true;
    EXPECT_FALSE(brief_layout::Simple(99));
    brief_layout::fullRequested = false;
}

// ---- STATUS TRIAL: one word per claim (ClaimState.h), on debate 94's shape ----
namespace {
rendering_info::FullDebateViewInfo StateDebate() {
    rendering_info::FullDebateViewInfo info;
    auto& tree = *info.mutable_full_debate_tree();
    auto node = [&](int id, int voice, const std::string& camp) {
        auto* n = tree.add_nodes();
        n->set_claim_id(id);
        n->set_voice_id(voice);
        n->set_voice_camp(camp);
    };
    // Stored as the tree is: a support runs parent -> child, a challenge challenger -> target.
    auto support = [&](int child, int parent, const std::string& basis) {
        auto* l = tree.add_links();
        l->set_from_claim_id(parent); l->set_to_claim_id(child);
        l->set_link_type(rendering_info::FULL_DEBATE_TREE_PARENT_CHILD);
        l->set_connection(basis); l->set_link_id(tree.links_size());
    };
    auto challenge = [&](int by, int target) {
        auto* l = tree.add_links();
        l->set_from_claim_id(by); l->set_to_claim_id(target);
        l->set_link_type(rendering_info::FULL_DEBATE_TREE_CHALLENGE);
        l->set_connection("INFERENTIAL"); l->set_link_id(tree.links_size());
    };
    node(1, Berry, "skeptic");
    node(2, Berry, "skeptic");        support(2, 1, "EVIDENTIAL");
    node(3, Cawley, "mainstream");    challenge(3, 1);
    node(4, Ipcc, "mainstream");      support(4, 3, "EVIDENTIAL");
    node(5, Singer, "skeptic");       support(5, 3, "AGREES");
    node(6, Berry, "skeptic");        challenge(6, 3);
    node(7, Other, "skeptic");        challenge(7, 6);
    return info;
}
}  // namespace

TEST(ClaimState, NamesWhatTheEngineFound) {
    auto words = claim_state::WordsFor(StateDebate(), nameOf);
    EXPECT_EQ(words[1], "Open");            // its challenge has a reply, and still stands
    EXPECT_EQ(words[2], "Not challenged");
    EXPECT_EQ(words[3], "Answered");        // held by both camps, but challenged: not "Agreed"
    EXPECT_EQ(words[5], "Not challenged");
    EXPECT_EQ(words[6], "Reply waiting");
    EXPECT_EQ(words[7], "Not challenged");
}

TEST(ClaimState, AgreedOnlyWhenNobodyChallengesIt) {
    auto info = StateDebate();
    auto& links = *info.mutable_full_debate_tree()->mutable_links();
    for (int i = links.size() - 1; i >= 0; --i) {
        if (links.Get(i).from_claim_id() == 6) links.DeleteSubrange(i, 1);
    }
    EXPECT_EQ(claim_state::WordsFor(info, nameOf)[3], "Agreed");
}

// Debate 98's topic: nothing challenges it but whole subdebates.
TEST(ClaimState, ASubdebateAgainstAClaimLeavesItOpen) {
    auto info = StateDebate();
    auto* top = info.mutable_full_debate_tree()->add_nodes();
    top->set_claim_id(9); top->set_voice_id(Ipcc); top->set_voice_camp("mainstream");
    auto* l = info.mutable_full_debate_tree()->add_links();
    l->set_from_claim_id(1); l->set_to_claim_id(9);
    l->set_link_type(rendering_info::FULL_DEBATE_TREE_CHALLENGE);
    l->set_connection("SUBDEBATE"); l->set_link_id(50);
    EXPECT_EQ(claim_state::WordsFor(info, nameOf)[9], "Open");
}

TEST(ClaimState, OnlyAConcessionClosesAClaim) {
    auto info = StateDebate();
    int given = 0;
    for (const auto& l : info.full_debate_tree().links()) if (l.from_claim_id() == 7) given = l.link_id();
    info.add_conceded_relation_ids(given);
    info.add_conceder_ids(Berry);
    EXPECT_EQ(claim_state::WordsFor(info, nameOf)[6], "Conceded");
}

// ---- A challenge aimed at a step (a relation), not at a claim ----
namespace {
// Debate 94: 2 supports 1; 3 challenges that step; 6 challenges 3; 7 challenges
// the step from 6 to 3.
Builder StepDebate() {
    Builder b;
    b.claim(1, Berry, "skeptic");
    b.claim(2, Berry, "skeptic");
    b.claim(3, Cawley, "mainstream");
    b.claim(6, Berry, "skeptic");
    b.claim(7, Other, "skeptic");
    const int reason = b.link(2, 1, false);
    auto aim = [&](int rel, int at) { (*b.col.mutable_links_by_id())[rel].set_to_relation_id(at); };
    aim(b.link(3, 1, true), reason);
    const int answer = b.link(6, 3, true);
    aim(b.link(7, 3, true), answer);
    return b;
}
}  // namespace

TEST(StepChallenge, LandsOnTheSideItSpeaksAgainst) {
    const branch::Tree tree = branch::TreeOf(StepDebate().col);
    EXPECT_EQ(tree.parentOf.at(3), 1);  // a reason's step: the claim the reason is for
    EXPECT_TRUE(tree.parentStep.at(3).againstReasoning);
    EXPECT_FALSE(tree.parentStep.at(3).againstItsStep);
    EXPECT_EQ(tree.parentOf.at(7), 6);  // a challenge's step: the claim making it, not the one it hits
    EXPECT_TRUE(tree.parentStep.at(7).againstItsStep);
}

TEST(StepChallenge, ABranchFromThatClaimKeepsIt) {
    const branch::Tree tree = branch::TreeOf(branch::BranchOf(StepDebate().col, 6));
    ASSERT_TRUE(tree.parentOf.count(7));
    EXPECT_EQ(tree.parentOf.at(7), 6);
}

TEST(ClaimState, AStepChallengedLeavesTheClaimUnchallenged) {
    auto info = StateDebate();
    int answer = 0;
    for (const auto& l : info.full_debate_tree().links()) if (l.from_claim_id() == 6) answer = l.link_id();
    for (auto& l : *info.mutable_full_debate_tree()->mutable_links()) if (l.from_claim_id() == 7) l.set_to_relation_id(answer);
    auto words = claim_state::WordsFor(info, nameOf);
    EXPECT_EQ(words[6], "Not challenged");
    EXPECT_EQ(words[3], "Answered");  // the challenge to it no longer stands unanswered
}
