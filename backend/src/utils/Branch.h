#pragma once

// One claim and everything under it: a branch of a debate, read as if it were
// a small debate of its own. What the Brief's focus view is drawn from.
//
// "Under" follows every relation down: a claim's reasons (supports), the
// challenges to it, and challenges to an argument (a step). Those land on the
// claim whose side the argument is on: the claim a reason is for, or, when the
// argument is itself a challenge, the claim that makes it. A relation is kept
// in a branch only when both of its ends are in it, so the copy has exactly
// one claim with nothing above it: the top.

#include "debate.pb.h"
#include "collection.pb.h"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace branch {

// One step down: the claim under, and how it got there.
struct Step {
    int claimId = 0;
    int relationId = 0;
    // Offered against the claim above (a challenge), not for it.
    bool against = false;
    // The challenge is aimed at an argument for the claim, not the claim.
    bool againstReasoning = false;
    // ...and that argument is the claim above's own challenge to something else:
    // what is disputed is the step from it, not the claim.
    bool againstItsStep = false;
    // The argument it is aimed at; 0 when it is aimed at a claim.
    int attackedRelationId = 0;
    // The relation's basis (EVIDENTIAL, AGREES, ...).
    std::string basis;
};

struct Tree {
    // Claim -> what is directly under it, in the order it was added.
    std::map<int, std::vector<Step>> under;
    // Claim -> how it hangs from its first parent (lowest relation id). A claim
    // under two parents keeps the first, as the Brief does.
    std::map<int, Step> parentStep;
    std::map<int, int> parentOf;
};

// The claim a relation is ultimately aimed at: a relation aimed at another
// relation lands on the claim that one is for. Aimed at a challenge, it lands on
// the claim that makes the challenge: it speaks against that side, so landing it
// on what the challenge hits would read as one more attack on its own ally.
inline int TargetClaimOf(const debate::Collection& c, const debate::Relationship& rel, bool* viaRelation = nullptr) {
    if (viaRelation) *viaRelation = false;
    const debate::Relationship* cur = &rel;
    for (int guard = 0; guard < 8; ++guard) {
        if (cur->to_case() == debate::Relationship::kToClaimId) return cur->to_claim_id();
        if (cur->to_case() != debate::Relationship::kToRelationId) return 0;
        if (viaRelation) *viaRelation = true;
        auto it = c.links_by_id().find(cur->to_relation_id());
        if (it == c.links_by_id().end()) return 0;
        cur = &it->second;
        if (cur->role() == debate::OPPOSES && cur->from_claim_ids_size() > 0) return cur->from_claim_ids(0);
    }
    return 0;
}

inline Tree TreeOf(const debate::Collection& c) {
    std::vector<const debate::Relationship*> rels;
    for (const auto& entry : c.links_by_id()) rels.push_back(&entry.second);
    std::sort(rels.begin(), rels.end(), [](const debate::Relationship* a, const debate::Relationship* b) {
        return a->id() < b->id();
    });
    Tree tree;
    for (const debate::Relationship* rel : rels) {
        bool viaRelation = false;
        const int target = TargetClaimOf(c, *rel, &viaRelation);
        if (target <= 0) continue;
        for (int from : rel->from_claim_ids()) {
            if (from == target || !c.claims_by_id().count(from)) continue;
            Step step;
            step.claimId = from;
            step.relationId = rel->id();
            step.against = rel->role() == debate::OPPOSES;
            step.againstReasoning = viaRelation;
            step.basis = rel->basis();
            if (viaRelation) {
                step.attackedRelationId = rel->to_relation_id();
                auto attacked = c.links_by_id().find(rel->to_relation_id());
                step.againstItsStep = attacked != c.links_by_id().end() && attacked->second.role() == debate::OPPOSES;
            }
            tree.under[target].push_back(step);
            if (!tree.parentOf.count(from)) {
                tree.parentOf[from] = target;
                tree.parentStep[from] = step;
            }
        }
    }
    return tree;
}

// `top` and every claim under it.
inline std::set<int> Below(const Tree& tree, int top) {
    std::set<int> inside{top};
    std::vector<int> todo{top};
    while (!todo.empty()) {
        const int id = todo.back();
        todo.pop_back();
        auto it = tree.under.find(id);
        if (it == tree.under.end()) continue;
        for (const Step& step : it->second) {
            if (inside.insert(step.claimId).second) todo.push_back(step.claimId);
        }
    }
    return inside;
}

// Whether someone answered `reply` further down: not the reply itself, but a
// reason given for it (or a reason for that). `theirs` says whose a claim is.
// They have not replied to it directly, and a reader is told just that.
inline bool AnsweredFurtherDown(const Tree& tree, int reply, const std::function<bool(int)>& theirs) {
    std::set<int> seen{reply};
    std::vector<int> todo{reply};
    while (!todo.empty()) {
        const int id = todo.back();
        todo.pop_back();
        auto it = tree.under.find(id);
        if (it == tree.under.end()) continue;
        for (const Step& step : it->second) {
            if (step.against) {
                if (id != reply && theirs(step.claimId)) return true;
            } else if (seen.insert(step.claimId).second) {
                todo.push_back(step.claimId);
            }
        }
    }
    return false;
}

inline bool HasAnythingUnder(const Tree& tree, int id) {
    auto it = tree.under.find(id);
    return it != tree.under.end() && !it->second.empty();
}

// From the top of the debate down to `id`, by first parents: {root, ..., id}.
inline std::vector<int> PathTo(const Tree& tree, int id) {
    std::vector<int> path{id};
    std::set<int> seen{id};
    for (auto it = tree.parentOf.find(id); it != tree.parentOf.end(); it = tree.parentOf.find(path.back())) {
        if (!seen.insert(it->second).second) break;  // a loop: stop where it closes
        path.push_back(it->second);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

// The claim a focus view is drawn around: the one asked for if anything is
// under it, else its parent, with the one asked for picked out. 0 if neither.
struct FocusPick {
    int top = 0;
    int highlight = 0;
};
inline FocusPick PickFocus(const Tree& tree, int asked) {
    FocusPick pick;
    if (asked <= 0) return pick;
    if (HasAnythingUnder(tree, asked)) {
        pick.top = asked;
        return pick;
    }
    auto parent = tree.parentOf.find(asked);
    if (parent == tree.parentOf.end()) return pick;
    pick.top = parent->second;
    pick.highlight = asked;
    return pick;
}

// One line of an unfolded branch.
struct Row {
    Step step;
    // 1 = directly under the top.
    int depth = 1;
    // Set where the view stops unfolding: how many claims are under this one
    // and not shown. Clicking the fold re-centres on it.
    int folded = 0;
};

// What a focus view shows under `top`. Its direct replies always; then down
// each one for as long as it is a single line (one reply, then one reply to
// that), which reads top to bottom as an exchange. Where a claim has more than
// one reply, or `cap` claims are already shown, it folds. `all` unfolds the
// whole branch instead. Folding never hides a direct reply.
inline std::vector<Row> Unfold(const Tree& tree, int top, int cap, bool all) {
    std::vector<Row> rows;
    std::set<int> seen{top};
    auto underOf = [&](int id) {
        std::vector<Step> out;
        auto it = tree.under.find(id);
        if (it == tree.under.end()) return out;
        for (const Step& s : it->second) {
            if (!seen.count(s.claimId)) out.push_back(s);
        }
        return out;
    };
    auto hidden = [&](int id) { return static_cast<int>(Below(tree, id).size()) - 1; };
    if (all) {
        std::vector<std::pair<Step, int>> todo;
        std::vector<Step> first = underOf(top);
        for (auto it = first.rbegin(); it != first.rend(); ++it) todo.push_back({*it, 1});
        while (!todo.empty()) {
            auto [step, depth] = todo.back();
            todo.pop_back();
            if (!seen.insert(step.claimId).second) continue;
            rows.push_back({step, depth, 0});
            std::vector<Step> next = underOf(step.claimId);
            for (auto it = next.rbegin(); it != next.rend(); ++it) todo.push_back({*it, depth + 1});
        }
        return rows;
    }
    const std::vector<Step> direct = underOf(top);
    for (const Step& s : direct) seen.insert(s.claimId);
    int shown = static_cast<int>(direct.size());
    for (const Step& s : direct) {
        rows.push_back({s, 1, 0});
        int cur = s.claimId;
        int depth = 1;
        while (true) {
            const std::vector<Step> next = underOf(cur);
            if (next.empty()) break;
            if (next.size() > 1 || shown >= cap) {
                rows.back().folded = hidden(cur);
                break;
            }
            seen.insert(next.front().claimId);
            rows.push_back({next.front(), ++depth, 0});
            ++shown;
            cur = next.front().claimId;
        }
    }
    return rows;
}

// How many claims an unfolding shows before it folds the rest. One constant,
// shared by the focus Brief and the map; DEBATE_UNFOLD_CAP overrides it, for
// trying other sizes locally.
constexpr int kUnfoldCap = 10;
inline int UnfoldCap() {
    const char* env = std::getenv("DEBATE_UNFOLD_CAP");
    const int n = env ? std::atoi(env) : 0;
    return n > 0 ? n : kUnfoldCap;
}

// What opening each claim on the map shows: for every claim with anything
// under it, the claims Unfold would show under it. The map opens a claim by
// adding exactly these, so it and the focus Brief unfold by one rule.
inline std::map<int, std::vector<int>> OpensOf(const Tree& tree, int cap) {
    std::map<int, std::vector<int>> out;
    for (const auto& entry : tree.under) {
        if (entry.second.empty()) continue;
        std::vector<int>& ids = out[entry.first];
        for (const Row& r : Unfold(tree, entry.first, cap, false)) ids.push_back(r.step.claimId);
    }
    return out;
}

// A copy of the collection holding only the branch under `top`: its claims,
// and the relations with both ends inside it. Claims keep their statuses, so
// who holds what is what it is in the whole debate.
inline debate::Collection BranchOf(const debate::Collection& c, int top) {
    const std::set<int> inside = Below(TreeOf(c), top);
    debate::Collection out;
    for (const auto& entry : c.claims_by_id()) {
        if (inside.count(entry.first)) (*out.mutable_claims_by_id())[entry.first] = entry.second;
    }
    // A relation aimed at a relation needs that one kept too: go round until
    // nothing more is added.
    bool added = true;
    while (added) {
        added = false;
        for (const auto& entry : c.links_by_id()) {
            const debate::Relationship& rel = entry.second;
            if (out.links_by_id().count(entry.first)) continue;
            bool fromInside = rel.from_claim_ids_size() > 0;
            for (int from : rel.from_claim_ids()) fromInside = fromInside && inside.count(from) > 0;
            if (!fromInside) continue;
            const bool toInside = rel.to_case() == debate::Relationship::kToClaimId
                                      ? inside.count(rel.to_claim_id()) > 0
                                      : rel.to_case() == debate::Relationship::kToRelationId &&
                                            out.links_by_id().count(rel.to_relation_id()) > 0;
            if (!toInside) continue;
            (*out.mutable_links_by_id())[entry.first] = rel;
            added = true;
        }
    }
    // A challenge to the step from `top` itself: that step leads out of the
    // branch, so here the challenge hangs from the claim the step starts at.
    for (const auto& entry : c.links_by_id()) {
        const debate::Relationship& rel = entry.second;
        if (out.links_by_id().count(entry.first) || rel.to_case() != debate::Relationship::kToRelationId) continue;
        const int target = TargetClaimOf(c, rel);
        bool fromInside = rel.from_claim_ids_size() > 0;
        for (int from : rel.from_claim_ids()) fromInside = fromInside && from != target && inside.count(from) > 0;
        if (!fromInside || !inside.count(target)) continue;
        debate::Relationship kept = rel;
        kept.set_to_claim_id(target);
        (*out.mutable_links_by_id())[entry.first] = kept;
    }
    return out;
}

}  // namespace branch
