#pragma once

#include "BasisRegistry.h"
#include "debate.pb.h"
#include "rendering_info.pb.h"

#include <array>
#include <map>
#include <string>
#include <vector>

// A group: a claim with subdebates under it. It has no truth of its own, so in
// place of a status it shows how its subdebates stand for this viewer. A
// subdebate is a link, and like any link it either supports or challenges, so
// the two are counted apart: "true" means opposite things on each side. A
// subdebate that is itself a group has no truth either, so it is counted apart
// too: it has its own tally.
struct SubdebateTally {
    struct Side {
        int trueCount = 0;
        int falseCount = 0;
        int undetermined = 0;

        std::string counts() const {
            return std::to_string(trueCount) + " true, " + std::to_string(falseCount) + " false, " +
                   std::to_string(undetermined) + " undetermined";
        }
    };

    int total = 0;
    int groups = 0;
    Side supporting;
    Side against;

    bool hasAgainst() const { return against.trueCount + against.falseCount + against.undetermined > 0; }

    std::string heading() const {
        std::string out = std::to_string(total) + (total == 1 ? " subdebate" : " subdebates");
        if (groups > 0) out += ", " + std::to_string(groups) + (groups == 1 ? " with its own" : " with their own");
        return out;
    }

    // The side panel's line.
    std::string summary() const {
        if (!hasAgainst()) return heading() + ": " + supporting.counts();
        return heading() + ". For: " + supporting.counts() + ". Against: " + against.counts() + ".";
    }

    // The two lines on the map's box.
    std::array<std::string, 2> lines() const {
        if (!hasAgainst()) return {heading(), supporting.counts()};
        return {"For: " + supporting.counts(), "Against: " + against.counts()};
    }
};

// Whether this relation makes `claimId` a group. Stored rows run parent -> child
// for a support and challenger -> challenged for a challenge, so the group is
// at a different end of each.
inline bool MakesGroupOf(const debate::Relationship& rel, int claimId) {
    if (!bases::Groups(rel.basis())) return false;
    if (rel.role() == debate::SUPPORTS) return rel.link().connect_from() == claimId;
    return rel.role() == debate::OPPOSES && rel.link().connect_to() == claimId;
}

// Every group in the tree by claim id. The tree's statuses are the viewer's.
inline std::map<int, SubdebateTally> TallySubdebates(const rendering_info::FullDebateTree& tree) {
    std::map<int, debate::ClaimStatus> statusOf;
    for (const auto& node : tree.nodes()) {
        statusOf[node.claim_id()] = node.status();
    }
    struct Subdebate {
        int group;
        int claim;
        bool against;
    };
    std::vector<Subdebate> subdebates;
    std::map<int, bool> isGroup;
    for (const auto& link : tree.links()) {
        if (!bases::Groups(link.connection())) continue;
        const bool against = link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE;
        const int group = against ? link.to_claim_id() : link.from_claim_id();
        subdebates.push_back({group, against ? link.from_claim_id() : link.to_claim_id(), against});
        isGroup[group] = true;
    }
    std::map<int, SubdebateTally> tallies;
    for (const Subdebate& sub : subdebates) {
        SubdebateTally& tally = tallies[sub.group];
        ++tally.total;
        if (isGroup.count(sub.claim) > 0) {
            ++tally.groups;
            continue;
        }
        SubdebateTally::Side& side = sub.against ? tally.against : tally.supporting;
        auto status = statusOf.find(sub.claim);
        if (status == statusOf.end() || status->second == debate::ClaimStatus::UNDETERMINED) {
            ++side.undetermined;
        } else if (status->second == debate::ClaimStatus::TRUE_CLAIM) {
            ++side.trueCount;
        } else {
            ++side.falseCount;
        }
    }
    return tallies;
}
