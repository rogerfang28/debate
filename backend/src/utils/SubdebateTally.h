#pragma once

#include "BasisRegistry.h"
#include "rendering_info.pb.h"

#include <map>
#include <string>

// A group: a claim with subdebates under it. It has no truth of its own, so in
// place of a status it shows how its subdebates stand for this viewer. A
// subdebate that is itself a group has no truth either, so it is counted
// apart: it has its own tally.
struct SubdebateTally {
    int total = 0;
    int trueCount = 0;
    int falseCount = 0;
    int undetermined = 0;
    int groups = 0;

    bool isGroup() const { return total > 0; }

    std::string heading() const {
        std::string out = std::to_string(total) + (total == 1 ? " subdebate" : " subdebates");
        if (groups > 0) out += ", " + std::to_string(groups) + (groups == 1 ? " with its own" : " with their own");
        return out;
    }

    std::string counts() const {
        return std::to_string(trueCount) + " true, " + std::to_string(falseCount) + " false, " +
               std::to_string(undetermined) + " undetermined";
    }
};

// Every group in the tree by claim id. The tree's statuses are the viewer's.
inline std::map<int, SubdebateTally> TallySubdebates(const rendering_info::FullDebateTree& tree) {
    std::map<int, debate::ClaimStatus> statusOf;
    for (const auto& node : tree.nodes()) {
        statusOf[node.claim_id()] = node.status();
    }
    auto isSubdebateLink = [](const rendering_info::FullDebateTreeLink& link) {
        return link.link_type() == rendering_info::FULL_DEBATE_TREE_PARENT_CHILD && bases::Groups(link.connection());
    };
    std::map<int, bool> isGroup;
    for (const auto& link : tree.links()) {
        if (isSubdebateLink(link)) isGroup[link.from_claim_id()] = true;
    }
    std::map<int, SubdebateTally> tallies;
    for (const auto& link : tree.links()) {
        if (!isSubdebateLink(link)) continue;
        SubdebateTally& tally = tallies[link.from_claim_id()];
        ++tally.total;
        if (isGroup.count(link.to_claim_id()) > 0) {
            ++tally.groups;
            continue;
        }
        auto status = statusOf.find(link.to_claim_id());
        if (status == statusOf.end() || status->second == debate::ClaimStatus::UNDETERMINED) {
            ++tally.undetermined;
        } else if (status->second == debate::ClaimStatus::TRUE_CLAIM) {
            ++tally.trueCount;
        } else {
            ++tally.falseCount;
        }
    }
    return tallies;
}
