#pragma once

#include "BasisRegistry.h"
#include "debate.pb.h"
#include "rendering_info.pb.h"

#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <set>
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

// What has become of a claim, for every viewer alike. A challenge only counts
// against what it hits while it stands itself: answered, it no longer does.
enum class ClaimOutcome {
    Untouched,   // never challenged
    Defended,    // challenged, and no challenge to it still stands
    Challenged,  // a challenge to it stands
    Conceded,    // its holder gave it up
};

// How one subdebate is going: what has become of each side's claims. Sides are
// counted against the topic, not the subdebate's own claim, so rows worded
// either way read alike, and judged as shares of the side, so having more claims
// is not by itself leading. It says who has been answered, not who is right.
struct SubdebateScore {
    struct Side {
        int claims = 0;
        int defended = 0;
        int challenged = 0;
        // Of those being challenged, how many face a challenge nobody has
        // replied to at all. Not a defeat: only a concession is.
        int unanswered = 0;
        int conceded = 0;
        int untouched = 0;

        double underFire() const { return claims == 0 ? 0 : static_cast<double>(challenged + conceded) / claims; }

        std::string words() const {
            if (claims == 0) return "no claims.";
            std::string parts;
            auto add = [&](int count, const std::string& what) {
                if (count == 0) return;
                parts += (parts.empty() ? "" : ", ") + std::to_string(count) + " " + what;
            };
            add(defended, "defended");
            if (challenged > 0) {
                std::string what = "being challenged";
                if (unanswered == challenged) {
                    what += unanswered == 1 ? " with no reply yet" : " (all with no reply yet)";
                } else if (unanswered > 0) {
                    what += " (" + std::to_string(unanswered) + " with no reply yet)";
                }
                add(challenged, what);
            }
            add(conceded, "conceded");
            add(untouched, "never challenged");
            return std::to_string(claims) + (claims == 1 ? " claim. " : " claims. ") + parts + ".";
        }

        std::string json() const {
            return "{\"claims\":" + std::to_string(claims) + ",\"defended\":" + std::to_string(defended) +
                   ",\"challenged\":" + std::to_string(challenged) + ",\"unanswered\":" + std::to_string(unanswered) +
                   ",\"conceded\":" + std::to_string(conceded) + ",\"untouched\":" + std::to_string(untouched) + "}";
        }
    };

    Side forTopic;
    Side againstTopic;
    ClaimOutcome top = ClaimOutcome::Untouched;
    // Who gave up the subdebate's own claim; 0 if nobody has.
    int concederId = 0;
    // The group it belongs to, and whether it is a subdebate against it.
    int group = 0;
    bool against = false;

    bool touched() const {
        return forTopic.defended + forTopic.challenged + forTopic.conceded + againstTopic.defended +
                   againstTopic.challenged + againstTopic.conceded > 0;
    }
    // How far apart the two sides are; a side's size doesn't come into it.
    double gap() const { return std::abs(forTopic.underFire() - againstTopic.underFire()); }

    // Which way it leans, counted against the topic: 1 for it, -1 against it,
    // 0 even. It leans toward the side with a smaller share of that side's claims is under a
    // standing challenge or conceded. Only a concession of the subdebate's own
    // claim settles it: then the other side has won.
    int lead() const {
        if (top == ClaimOutcome::Conceded) return against ? 1 : -1;
        if (!touched() || gap() < 0.1) return 0;
        return forTopic.underFire() < againstTopic.underFire() ? 1 : -1;
    }
    bool won() const { return top == ClaimOutcome::Conceded; }

    // The map's pill.
    std::string leadWords() const {
        if (!touched() && !won()) return "Not challenged";
        if (lead() == 0) return "Even";
        if (won()) return lead() > 0 ? "For wins" : "Against wins";
        return lead() > 0 ? "Leaning for" : "Leaning against";
    }

    std::string label() const {
        if (top == ClaimOutcome::Conceded) return "Conceded";
        if (!touched()) return "Not challenged";
        if (lead() == 0) return "Contested, even";
        const std::string toward = lead() > 0 ? "toward the topic" : "against the topic";
        return gap() >= 0.5 ? "One-sided " + toward : "Contested, leaning " + toward;
    }

    // Most telling first.
    int rank() const {
        if (top == ClaimOutcome::Conceded) return 0;
        if (!touched()) return 3;
        return gap() >= 0.5 ? 1 : 2;
    }

    std::string topWords() const {
        switch (top) {
            case ClaimOutcome::Defended: return "defended";
            case ClaimOutcome::Challenged: return "being challenged";
            case ClaimOutcome::Conceded: return "conceded";
            default: return "never challenged";
        }
    }

    // One line for a card on the map, where height is scarce: for the topic,
    // then against it.
    std::string summary() const {
        if (!touched()) return "Never challenged";
        auto pair = [](int forCount, int againstCount) {
            return std::to_string(forCount) + "\xE2\x80\x93" + std::to_string(againstCount);
        };
        std::string out = "Defended " + pair(forTopic.defended, againstTopic.defended) + ", challenged " +
                          pair(forTopic.challenged, againstTopic.challenged);
        if (forTopic.unanswered + againstTopic.unanswered > 0) {
            out += " (no reply " + pair(forTopic.unanswered, againstTopic.unanswered) + ")";
        }
        if (forTopic.conceded + againstTopic.conceded > 0) {
            out += ", conceded " + pair(forTopic.conceded, againstTopic.conceded);
        }
        return out;
    }

    // For the map. Plain words and digits, so nothing to escape.
    std::string json() const {
        return "{\"summary\":\"" + summary() + "\",\"label\":\"" + label() + "\",\"lead\":" + std::to_string(lead()) +
               ",\"leadWords\":\"" + leadWords() + "\",\"won\":" + (won() ? "true" : "false") +
               ",\"group\":" + std::to_string(group) + ",\"for\":" + forTopic.json() +
               ",\"against\":" + againstTopic.json() + "}";
    }
};

// Every subdebate in the tree by its top claim. One that is itself a group has
// no score: it has its own tally.
inline std::map<int, SubdebateScore> ScoreSubdebates(const rendering_info::FullDebateViewInfo& info) {
    const rendering_info::FullDebateTree& tree = info.full_debate_tree();
    const std::set<int> concessionBoxes(info.concession_claim_ids().begin(), info.concession_claim_ids().end());

    // Giving way on a challenge gives up the claim it hits.
    std::map<int, int> relationTarget;
    for (const auto& link : tree.links()) {
        if (link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE) relationTarget[link.link_id()] = link.to_claim_id();
    }
    std::map<int, int> concederOf;
    for (int i = 0; i < info.conceded_relation_ids_size() && i < info.conceder_ids_size(); ++i) {
        auto target = relationTarget.find(info.conceded_relation_ids(i));
        if (target != relationTarget.end()) concederOf.emplace(target->second, info.conceder_ids(i));
    }

    struct Under {
        int claim;
        bool challenge;
        // A concession box isn't a point of its own, but the argument goes on
        // under it, and it speaks for whoever gave way: the other side from the
        // challenge it hangs under.
        bool box;
    };
    std::map<int, std::vector<Under>> below;
    std::set<int> groups;
    for (const auto& link : tree.links()) {
        const bool challenge = link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE;
        if (bases::Groups(link.connection())) {
            groups.insert(challenge ? link.to_claim_id() : link.from_claim_id());
            continue;
        }
        const int above = challenge ? link.to_claim_id() : link.from_claim_id();
        const int under = challenge ? link.from_claim_id() : link.to_claim_id();
        below[above].push_back({under, challenge, concessionBoxes.count(under) > 0});
    }

    std::map<int, ClaimOutcome> outcomes;
    std::function<ClaimOutcome(int)> outcomeOf = [&](int claim) {
        auto known = outcomes.find(claim);
        if (known != outcomes.end()) return known->second;
        outcomes[claim] = ClaimOutcome::Untouched;  // In case a loop leads back here.
        ClaimOutcome outcome = ClaimOutcome::Untouched;
        for (const Under& under : below[claim]) {
            if (!under.challenge) continue;
            if (outcome == ClaimOutcome::Untouched) outcome = ClaimOutcome::Defended;
            const ClaimOutcome challenger = outcomeOf(under.claim);
            if (challenger == ClaimOutcome::Untouched || challenger == ClaimOutcome::Defended) outcome = ClaimOutcome::Challenged;
        }
        if (concederOf.count(claim) > 0) outcome = ClaimOutcome::Conceded;
        outcomes[claim] = outcome;
        return outcome;
    };
    // Being challenged by something nobody has replied to at all.
    auto unanswered = [&](int claim) {
        if (outcomeOf(claim) != ClaimOutcome::Challenged) return false;
        for (const Under& under : below[claim]) {
            if (under.challenge && outcomeOf(under.claim) == ClaimOutcome::Untouched) return true;
        }
        return false;
    };

    std::map<int, SubdebateScore> scores;
    for (const auto& link : tree.links()) {
        if (!bases::Groups(link.connection())) continue;
        const bool against = link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE;
        const int top = against ? link.from_claim_id() : link.to_claim_id();
        if (groups.count(top) > 0) continue;

        SubdebateScore& score = scores[top];
        score.top = outcomeOf(top);
        score.group = against ? link.to_claim_id() : link.from_claim_id();
        score.against = against;
        auto conceder = concederOf.find(top);
        if (conceder != concederOf.end()) score.concederId = conceder->second;

        std::set<int> seen{top};
        struct Step {
            int claim;
            bool forTopic;
            bool box;
        };
        std::vector<Step> todo{{top, !against, false}};
        while (!todo.empty()) {
            const Step step = todo.back();
            todo.pop_back();
            if (!step.box) {
                SubdebateScore::Side& side = step.forTopic ? score.forTopic : score.againstTopic;
                ++side.claims;
                switch (outcomeOf(step.claim)) {
                    case ClaimOutcome::Defended: ++side.defended; break;
                    case ClaimOutcome::Challenged:
                        ++side.challenged;
                        if (unanswered(step.claim)) ++side.unanswered;
                        break;
                    case ClaimOutcome::Conceded: ++side.conceded; break;
                    default: ++side.untouched; break;
                }
            }
            for (const Under& under : below[step.claim]) {
                if (seen.insert(under.claim).second) {
                    todo.push_back({under.claim, under.challenge || under.box ? !step.forTopic : step.forTopic, under.box});
                }
            }
        }
    }
    return scores;
}

// Which way a group's subdebates are going, counted against the topic.
struct GroupLeads {
    int forTopic = 0;
    int againstTopic = 0;
    int even = 0;
    int untouched = 0;

    // For the Brief's verdict.
    std::string words() const {
        auto n = [](int count) { return std::to_string(count); };
        auto lean = [&](int count) { return n(count) + (count == 1 ? " leans" : " lean"); };
        std::string out = lean(forTopic) + " toward the topic and " + lean(againstTopic) + " against it";
        std::string rest;
        if (even > 0) rest += n(even) + (even == 1 ? " is even" : " are even");
        if (untouched > 0) rest += (rest.empty() ? "" : " and ") + n(untouched) + (untouched == 1 ? " is" : " are") + " not challenged";
        return out + (rest.empty() ? "." : "; " + rest + ".");
    }
};

inline std::map<int, GroupLeads> LeadsByGroup(const std::map<int, SubdebateScore>& scores) {
    std::map<int, GroupLeads> leads;
    for (const auto& [claimId, score] : scores) {
        GroupLeads& group = leads[score.group];
        if (!score.touched() && !score.won()) ++group.untouched;
        else if (score.lead() > 0) ++group.forTopic;
        else if (score.lead() < 0) ++group.againstTopic;
        else ++group.even;
    }
    return leads;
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
