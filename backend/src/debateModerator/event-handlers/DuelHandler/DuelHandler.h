#pragma once

#include <cstdint>
#include <functional>
#include <mutex>
#include <string>

#include "debate.pb.h"
#include "debate_event.pb.h"
#include "moderator_to_vr.pb.h"
#include "../../../utils/DebateWrapper.h"
#include "../../../database/debate/DatabaseWrapper.h"

// 1v1 matches: stores what utils/Duel.h decides, and keeps every other kind of
// change out of a match. The challenge and the concession themselves are the
// ordinary ones (ChallengeHandler, MoveLogger), run through `run`.
class DuelHandler {
public:
    // Held while a match is read and changed, so two presses (or a press and
    // the clock) are never both applied to the same turn.
    static std::unique_lock<std::recursive_mutex> Lock();

    static bool IsDuelEvent(debate_event::EventType type);

    // False when `debateId` is not a match (or not a debate).
    static bool Load(int debateId, debate::Debate* out, DebateWrapper& debateWrapper);

    // Makes the creator's new debate a match with them as the defender.
    static void MakeDuel(int debateId, int defenderId, DebateWrapper& debateWrapper);

    // Whether `inviteCode` can still take the attacker's seat.
    static bool CanAccept(int debateId, const std::string& inviteCode, DebateWrapper& debateWrapper);

    // A change made the ordinary way that would land in a match: refused, for
    // everybody, whatever page or hand-made request it came from. Deleting is
    // not here; DebateWrapper::deleteDebate refuses a match that has started.
    static bool BlocksOrdinaryChange(const debate_event::DebateEvent& event, int userId,
                                     DebateWrapper& debateWrapper);

    // A DUEL_* press. `run` carries out an ordinary event as the player,
    // logging it like any other.
    static void Handle(const debate_event::DebateEvent& event, int userId, int64_t now,
                       DebateWrapper& debateWrapper, DatabaseWrapper& databaseWrapper,
                       const std::function<void(debate_event::DebateEvent&)>& run);

    // What the page needs, with the clock applied first. False: not a match.
    static bool FillPage(int debateId, int viewerId, int64_t now, moderator_to_vr::DuelPage* out,
                         DebateWrapper& debateWrapper, DatabaseWrapper& databaseWrapper);

private:
    static void SettleAndSave(debate::Debate* d, int64_t now, DebateWrapper& debateWrapper,
                              DatabaseWrapper& databaseWrapper);
};
