#pragma once
// STATUS TRIAL (Dec 2026): one plain word per claim for the simple layout's
// outline rows and map cards. Nothing is worked out here; it only names what
// is already computed, and is the same for every reader:
//   Conceded        SubdebateTally.h Conceded: its holder gave it up
//   Agreed          CommonGround.h: voices from both camps hold it, nobody challenges it
//   Reply waiting   Challenged, by at least one claim nobody has replied to
//   Open            Challenged, every challenge has a reply, and one still stands; or
//                   a whole subdebate is set against it and has not been conceded
//   Answered        Defended: challenged, and no challenge to it still stands
//   Not challenged  Untouched, or only the step from it is challenged (a challenge
//                   aimed at its own challenge): the claim itself is not
// The top of a part keeps PartState.h's word, which speaks for the whole part
// and is the one the Brief's list shows. A waiting reply is never a loss.
// To remove: this file, OutcomeWalk::unanswered back to private, and the lines
// marked STATUS TRIAL in StepView.cc and the frontend.

#include "BasisRegistry.h"
#include "CommonGround.h"
#include "SubdebateTally.h"

#include <functional>
#include <map>
#include <set>
#include <string>

namespace claim_state {

inline std::map<int, std::string> WordsFor(const rendering_info::FullDebateViewInfo& info,
                                           const std::function<std::string(int)>& nameOf) {
    OutcomeWalk walk(info);
    const std::map<int, Agreement> agreements = FindAgreements(info, nameOf);
    const std::set<int> boxes(info.concession_claim_ids().begin(), info.concession_claim_ids().end());
    // Claims with a challenge aimed at the claim (or a reason for it), not only
    // at the step from it to what it challenges.
    const auto& tree = info.full_debate_tree();
    std::map<int, int> challenger;  // challenge relation -> the claim making it
    for (const auto& link : tree.links()) {
        if (link.is_challenge() || link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE) challenger[link.link_id()] = link.from_claim_id();
    }
    std::set<int> hitItself;
    for (const auto& link : tree.links()) {
        if (link.link_type() != rendering_info::FULL_DEBATE_TREE_CHALLENGE) continue;
        auto step = challenger.find(link.to_relation_id());
        if (link.to_relation_id() > 0 && step != challenger.end() && step->second == link.to_claim_id()) continue;
        hitItself.insert(link.to_claim_id());
    }
    // Claims with a subdebate against them: whether one of them still stands.
    std::map<int, bool> partAgainst;
    for (const auto& link : tree.links()) {
        if (link.link_type() != rendering_info::FULL_DEBATE_TREE_CHALLENGE || !bases::Groups(link.connection())) continue;
        partAgainst[link.to_claim_id()] |= walk.outcomeOf(link.from_claim_id()) != ClaimOutcome::Conceded;
    }
    std::map<int, std::string> out;
    for (const auto& node : info.full_debate_tree().nodes()) {
        const int id = node.claim_id();
        // A concession box is a move, not a point of its own.
        if (boxes.count(id) > 0) continue;
        const ClaimOutcome outcome = walk.outcomeOf(id);
        auto agreed = agreements.find(id);
        if (outcome == ClaimOutcome::Conceded) out[id] = "Conceded";
        else if (agreed != agreements.end() && agreed->second.dissenter.empty()) out[id] = "Agreed";
        else if (outcome == ClaimOutcome::Untouched && partAgainst.count(id) > 0) out[id] = partAgainst[id] ? "Open" : "Answered";
        else if (hitItself.count(id) == 0) out[id] = "Not challenged";
        else if (walk.unanswered(id)) out[id] = "Reply waiting";
        else if (outcome == ClaimOutcome::Challenged) out[id] = "Open";
        else if (outcome == ClaimOutcome::Defended) out[id] = "Answered";
        else out[id] = "Not challenged";
    }
    return out;
}

}  // namespace claim_state
