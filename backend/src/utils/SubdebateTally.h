#pragma once

#include "BasisRegistry.h"
#include "debate.pb.h"
#include "rendering_info.pb.h"

#include <array>
#include <cctype>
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
    // Challenges in it that nobody has replied to at all, counted one by one
    // (a claim with two such challenges counts two).
    int unansweredChallenges = 0;
    // Set from CommonGround.h when both camps hold the subdebate's own claim:
    // "Agreed by both sides" (", except X" for a lone challenger). Empty otherwise.
    std::string agreed;

    bool touched() const {
        return forTopic.defended + forTopic.challenged + forTopic.conceded + againstTopic.defended +
                   againstTopic.challenged + againstTopic.conceded > 0;
    }
    // Who has won, counted against the topic: 1 for it, -1 against it, 0 nobody.
    // Only a concession of the subdebate's own claim settles it. Nothing else
    // leans it either way: an unanswered challenge mostly means the conversation
    // stopped there, so counting it would favour whoever spoke last.
    int lead() const {
        if (top == ClaimOutcome::Conceded) return against ? 1 : -1;
        return 0;
    }
    bool won() const { return top == ClaimOutcome::Conceded; }

    // The map's pill: what state it is in, never a score. No count: the
    // unanswered challenges are mostly the last reply in each chain, from
    // either side, so a number there reads as objections and mostly measures
    // size. The counts are in the bars and the Brief, which say whose they are.
    std::string leadWords() const {
        if (won()) return lead() > 0 ? "For wins" : "Against wins";
        if (!agreed.empty()) return agreed;
        if (!touched()) return "Not challenged";
        return "Open";
    }

    // The Brief's line for it.
    std::string label() const {
        if (top == ClaimOutcome::Conceded) return "Conceded";
        if (!agreed.empty()) return agreed;
        if (!touched()) return "Not challenged";
        if (unansweredChallenges > 0) {
            return "Open: " + std::to_string(unansweredChallenges) +
                   (unansweredChallenges == 1 ? " challenge has" : " challenges have") + " no reply yet";
        }
        return "Open: every challenge has a reply";
    }

    // Most telling first: settled, then open with challenges nobody has
    // answered (most first, by unansweredChallenges), then all answered, then
    // agreed by both sides, then never challenged.
    int rank() const {
        if (top == ClaimOutcome::Conceded) return 0;
        if (!agreed.empty()) return 3;
        if (!touched()) return 4;
        return unansweredChallenges > 0 ? 1 : 2;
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

/// The walk under a claim: what has become of each claim, and how the claims
// under any one of them stand. Built once per page from the tree; shared by
// the subdebate scores and by a focused branch (ScoreFrom).
class OutcomeWalk {
public:
    explicit OutcomeWalk(const rendering_info::FullDebateViewInfo& info) {
        const rendering_info::FullDebateTree& tree = info.full_debate_tree();
        const std::set<int> concessionBoxes(info.concession_claim_ids().begin(), info.concession_claim_ids().end());
        // Giving way on a challenge gives up the claim it hits.
        std::map<int, int> relationTarget;
        for (const auto& link : tree.links()) {
            if (link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE) relationTarget[link.link_id()] = link.to_claim_id();
        }
        for (int i = 0; i < info.conceded_relation_ids_size() && i < info.conceder_ids_size(); ++i) {
            auto target = relationTarget.find(info.conceded_relation_ids(i));
            if (target != relationTarget.end()) concederOf_.emplace(target->second, info.conceder_ids(i));
        }
        for (const auto& link : tree.links()) {
            const bool challenge = link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE;
            if (bases::Groups(link.connection())) {
                groups_.insert(challenge ? link.to_claim_id() : link.from_claim_id());
                continue;
            }
            const int above = challenge ? link.to_claim_id() : link.from_claim_id();
            const int under = challenge ? link.from_claim_id() : link.to_claim_id();
            below_[above].push_back({under, challenge, concessionBoxes.count(under) > 0});
        }
    }

    bool isGroup(int claim) const { return groups_.count(claim) > 0; }
    int concederOf(int claim) const {
        auto it = concederOf_.find(claim);
        return it == concederOf_.end() ? 0 : it->second;
    }

    ClaimOutcome outcomeOf(int claim) {
        auto known = outcomes_.find(claim);
        if (known != outcomes_.end()) return known->second;
        outcomes_[claim] = ClaimOutcome::Untouched;  // In case a loop leads back here.
        ClaimOutcome outcome = ClaimOutcome::Untouched;
        for (const Under& under : below_[claim]) {
            if (!under.challenge) continue;
            if (outcome == ClaimOutcome::Untouched) outcome = ClaimOutcome::Defended;
            const ClaimOutcome challenger = outcomeOf(under.claim);
            if (challenger == ClaimOutcome::Untouched || challenger == ClaimOutcome::Defended) outcome = ClaimOutcome::Challenged;
        }
        if (concederOf_.count(claim) > 0) outcome = ClaimOutcome::Conceded;
        outcomes_[claim] = outcome;
        return outcome;
    }

    // Being challenged by something nobody has replied to at all.
    bool unanswered(int claim) {
        if (outcomeOf(claim) != ClaimOutcome::Challenged) return false;
        for (const Under& under : below_[claim]) {
            if (under.challenge && outcomeOf(under.claim) == ClaimOutcome::Untouched) return true;
        }
        return false;
    }

    // Everything under `top`, counted by side: `forTop` says which side `top`
    // itself is on.
    SubdebateScore score(int top, bool forTop) {
        SubdebateScore score;
        score.top = outcomeOf(top);
        score.concederId = concederOf(top);
        std::set<int> seen{top};
        struct Step {
            int claim;
            bool forTopic;
            bool box;
        };
        std::vector<Step> todo{{top, forTop, false}};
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
                        for (const Under& under : below_[step.claim]) {
                            if (under.challenge && outcomeOf(under.claim) == ClaimOutcome::Untouched) {
                                ++score.unansweredChallenges;
                            }
                        }
                        break;
                    case ClaimOutcome::Conceded: ++side.conceded; break;
                    default: ++side.untouched; break;
                }
            }
            for (const Under& under : below_[step.claim]) {
                if (seen.insert(under.claim).second) {
                    todo.push_back({under.claim, under.challenge || under.box ? !step.forTopic : step.forTopic, under.box});
                }
            }
        }
        return score;
    }

private:
    struct Under {
        int claim;
        bool challenge;
        // A concession box isn't a point of its own, but the argument goes on
        // under it, and it speaks for whoever gave way: the other side from the
        // challenge it hangs under.
        bool box;
    };
    std::map<int, std::vector<Under>> below_;
    std::set<int> groups_;
    std::map<int, int> concederOf_;
    std::map<int, ClaimOutcome> outcomes_;
};

// Every subdebate in the tree by its top claim. One that is itself a group has
// no score: it has its own tally.
inline std::map<int, SubdebateScore> ScoreSubdebates(const rendering_info::FullDebateViewInfo& info) {
    OutcomeWalk walk(info);
    std::map<int, SubdebateScore> scores;
    for (const auto& link : info.full_debate_tree().links()) {
        if (!bases::Groups(link.connection())) continue;
        const bool against = link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE;
        const int top = against ? link.from_claim_id() : link.to_claim_id();
        if (walk.isGroup(top)) continue;
        SubdebateScore score = walk.score(top, !against);
        score.group = against ? link.to_claim_id() : link.from_claim_id();
        score.against = against;
        scores[top] = score;
    }
    return scores;
}

// One claim and everything under it, as if it were the topic: "for" is for
// this claim. What a focused branch of the Brief shows.
inline SubdebateScore ScoreFrom(const rendering_info::FullDebateViewInfo& info, int top) {
    OutcomeWalk walk(info);
    return walk.score(top, true);
}

// Where a group's subdebates stand, counted against the topic: won by a
// concession, still open, or never challenged.
struct GroupLeads {
    int forTopic = 0;      // won by the side for the topic
    int againstTopic = 0;  // won by the side against it
    int open = 0;
    int agreed = 0;        // held by both camps; see CommonGround.h
    int untouched = 0;

    // For the Brief's verdict.
    std::string words() const {
        const int total = forTopic + againstTopic + open + agreed + untouched;
        if (total == 0) return "";
        if (open == total) return total == 1 ? "It is still open." : (total == 2 ? "Both" : "All " + std::to_string(total)) + std::string(" are still open.");
        std::vector<std::string> parts;
        auto add = [&](int count, const std::string& one, const std::string& many) {
            if (count > 0) parts.push_back(std::to_string(count) + " " + (count == 1 ? one : many));
        };
        add(forTopic, "has been won by the side for the topic", "have been won by the side for the topic");
        add(againstTopic, "has been won by the side against it", "have been won by the side against it");
        add(open, "is still open", "are still open");
        add(agreed, "is agreed by both sides", "are agreed by both sides");
        add(untouched, "is not challenged", "are not challenged");
        std::string out;
        for (size_t i = 0; i < parts.size(); ++i) {
            out += (i == 0 ? "" : i + 1 == parts.size() ? " and " : ", ") + parts[i];
        }
        out[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(out[0])));
        return out + ".";
    }
};

inline std::map<int, GroupLeads> LeadsByGroup(const std::map<int, SubdebateScore>& scores) {
    std::map<int, GroupLeads> leads;
    for (const auto& [claimId, score] : scores) {
        GroupLeads& group = leads[score.group];
        if (!score.won() && !score.agreed.empty()) ++group.agreed;
        else if (!score.touched() && !score.won()) ++group.untouched;
        else if (score.lead() > 0) ++group.forTopic;
        else if (score.lead() < 0) ++group.againstTopic;
        else ++group.open;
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
