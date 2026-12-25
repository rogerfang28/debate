#pragma once

#include <vector>

#include "debate.pb.h"

// Whether anyone but a debate's creator has made a move in it (a claim, a
// challenge, an agreement, a concession: the move log records them all, by
// who made them). Once someone has, the debate is theirs too and its creator
// can't delete it: nobody can wipe out a debate they are losing, with
// everyone's replies in it. It is the rule a 1v1 match follows once its
// second player joins. Claims the creator entered in a quoted person's voice
// are the creator's own moves.
namespace debate_lock {

inline bool OthersAdded(const std::vector<debate::Move>& moves, int creatorId) {
    for (const debate::Move& m : moves) {
        if (m.actor_id() > 0 && m.actor_id() != creatorId) return true;
    }
    return false;
}

}  // namespace debate_lock

#include <set>

namespace debate_lock {

// Whether anyone but `ownerId` has answered or taken a position on claim
// `claimId`: a relation to or from it (a reason, a challenge), or a challenge
// to such a relation (to the step), made by someone else; or a move of
// theirs aimed at it or at one of those relations (agreeing, disagreeing,
// conceding). Then it can't be deleted, even by whoever entered it: their
// reply is part of the argument now. Goes by who acted (the move log and
// relation creators), not by statuses, which quoted voices hold too.
inline bool OthersTouchedClaim(const debate::Collection& c, const std::vector<debate::Move>& moves, int claimId,
                               int ownerId) {
    auto byOthers = [&](int actor) { return actor > 0 && actor != ownerId; };
    std::set<int> touching;
    for (const auto& entry : c.links_by_id()) {
        const debate::Relationship& r = entry.second;
        bool touches = r.to_claim_id() == claimId;
        for (const int from : r.from_claim_ids()) touches = touches || from == claimId;
        if (!touches) continue;
        if (byOthers(r.creator_id())) return true;
        touching.insert(r.id());
    }
    for (const auto& entry : c.links_by_id()) {
        const debate::Relationship& r = entry.second;
        if (r.to_relation_id() > 0 && touching.count(r.to_relation_id()) && byOthers(r.creator_id())) return true;
    }
    for (const debate::Move& m : moves) {
        if (!byOthers(m.actor_id())) continue;
        if (m.target_type() == debate::TARGET_CLAIM && m.target_id() == claimId) return true;
        if (m.target_type() == debate::TARGET_RELATION && touching.count(m.target_id())) return true;
    }
    return false;
}

}  // namespace debate_lock
