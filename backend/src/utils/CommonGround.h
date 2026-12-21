#pragma once

#include "BasisRegistry.h"
#include "SubdebateTally.h"
#include "rendering_info.pb.h"

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

// Common ground between the two camps of a case, from what the voices said.
//
// A claim is common ground when voices from BOTH the mainstream and the
// skeptic camp hold it in their own words: it is theirs (its voice), or they
// restated it under it (an AGREES link, which carries their own quote). Camps
// are stated by whoever entered the case (Claim.voice_camp); nothing here is
// inferred from what else a voice argued, and a "neutral" voice counts for
// neither camp. A lone voice challenging it is named, not allowed to erase it:
// "agreed by both sides, except Harde". Two or more challengers and it is not
// common ground; it is a dispute.
struct Agreement {
    int claimId = 0;
    std::string sentence;
    std::set<std::string> mainstream;
    std::set<std::string> skeptic;
    std::string dissenter;  // the one voice challenging it, if any

    // The pill and the Brief's line.
    std::string words() const {
        return dissenter.empty() ? "Agreed by both sides" : "Agreed by both sides, except " + dissenter;
    }
};

inline std::map<int, Agreement> FindAgreements(const rendering_info::FullDebateViewInfo& info,
                                               const std::function<std::string(int)>& nameOf) {
    const rendering_info::FullDebateTree& tree = info.full_debate_tree();
    std::map<int, const rendering_info::FullDebateTreeNode*> nodes;
    for (const auto& node : tree.nodes()) nodes[node.claim_id()] = &node;
    auto voiceOf = [&](const rendering_info::FullDebateTreeNode& node) {
        return nameOf(node.voice_id() > 0 ? node.voice_id() : node.creator_id());
    };
    auto add = [](Agreement& a, const rendering_info::FullDebateTreeNode& node, const std::string& who) {
        if (who.empty()) return;
        if (node.voice_camp() == "mainstream") a.mainstream.insert(who);
        if (node.voice_camp() == "skeptic") a.skeptic.insert(who);
    };

    std::map<int, Agreement> candidates;
    for (const auto& node : tree.nodes()) {
        Agreement& a = candidates[node.claim_id()];
        a.claimId = node.claim_id();
        a.sentence = node.sentence();
        add(a, node, voiceOf(node));
    }
    // Restatements under a claim, and challenges to it. A support link runs
    // from the claim above to the one below; a challenge from challenger to target.
    std::map<int, std::set<std::string>> challengers;
    for (const auto& link : tree.links()) {
        const bool challenge = link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE;
        if (!challenge && bases::Restates(link.connection())) {
            auto above = candidates.find(link.from_claim_id());
            auto below = nodes.find(link.to_claim_id());
            if (above != candidates.end() && below != nodes.end()) add(above->second, *below->second, voiceOf(*below->second));
        } else if (challenge && !bases::Groups(link.connection())) {
            auto by = nodes.find(link.from_claim_id());
            if (by != nodes.end()) challengers[link.to_claim_id()].insert(voiceOf(*by->second));
        }
    }

    std::map<int, Agreement> out;
    for (auto& [claimId, a] : candidates) {
        if (a.mainstream.empty() || a.skeptic.empty()) continue;
        const std::set<std::string>& against = challengers[claimId];
        if (against.size() > 1) continue;
        if (against.size() == 1) a.dissenter = *against.begin();
        out.emplace(claimId, a);
    }
    return out;
}

// Gives each subdebate whose own claim is common ground its agreed words, for
// the pill and the Brief.
inline void MarkAgreed(std::map<int, SubdebateScore>& scores, const std::map<int, Agreement>& agreements) {
    for (auto& [claimId, score] : scores) {
        auto agreement = agreements.find(claimId);
        if (agreement != agreements.end()) score.agreed = agreement->second.words();
    }
}
