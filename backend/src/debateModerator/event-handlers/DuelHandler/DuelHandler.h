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
#include "../../buildResponse/debatePageResponse/BuildCollection.h"

// 1v1 matches: stores what utils/Duel.h decides. A match is played on the
// ordinary debate page with the ordinary buttons; every press that would
// change a match comes here first, and is either taken as a move of the
// player's turn, let through (opening and closing the ordinary forms), or
// refused. The challenge, reason and concession themselves are the ordinary
// ones (ChallengeHandler, MoveLogger), run through `run`.
class DuelHandler {
public:
    using Run = std::function<void(debate_event::DebateEvent&)>;

    // Held while a match is read and changed, so two presses (or a press and
    // the clock) are never both applied to the same turn.
    static std::unique_lock<std::recursive_mutex> Lock();

    static bool IsDuelEvent(debate_event::EventType type);

    // False when `debateId` is not a match (or not a debate).
    static bool Load(int debateId, debate::Debate* out, DebateWrapper& debateWrapper);

    // Makes the creator's new debate a match with them as the defender.
    // The match's rules, as its creator chose them on the New debate page
    // (null, or a choice not on offer: every default).
    static void MakeDuel(int debateId, int defenderId, DebateWrapper& debateWrapper,
                         const debate::DuelSettings* settings = nullptr);

    // Whether `inviteCode` can still take the attacker's seat.
    static bool CanAccept(int debateId, const std::string& inviteCode, DebateWrapper& debateWrapper);

    enum class Outcome {
        kNotMatch,  // lands in no match: the ordinary rules apply
        kProceed,   // in a match, and fine to handle the ordinary way
        kRefused,   // in a match, and not allowed (the player is told why)
        kHandled,   // in a match, and done here
    };
    // An ordinary press that would change a debate. Deleting a whole debate
    // is not here; DebateWrapper::deleteDebate refuses a match that started.
    static Outcome Ordinary(const debate_event::DebateEvent& event, int userId, int64_t now,
                            DebateWrapper& debateWrapper, DatabaseWrapper& databaseWrapper, const Run& run);

    // A DUEL_* press: join, take a move out, end the turn, no further challenge.
    static void Handle(const debate_event::DebateEvent& event, int userId, int64_t now,
                       DebateWrapper& debateWrapper, DatabaseWrapper& databaseWrapper, const Run& run);

    // What `viewerId` may not see of match `debateId` (the other player's
    // turn being written, anything never sent), and their own concessions in
    // the turn they are writing, as if made. False: not a match.
    static bool FilterFor(int debateId, int viewerId, int64_t now, DebateWrapper& debateWrapper,
                          CollectionFilter* out);

    // What the page needs, with the clock applied first. False: not a match.
    static bool FillPage(int debateId, int viewerId, int64_t now, moderator_to_vr::DuelPage* out,
                         DebateWrapper& debateWrapper, DatabaseWrapper& databaseWrapper);

private:
    static void SettleAndSave(debate::Debate* d, int64_t now, DebateWrapper& debateWrapper,
                              DatabaseWrapper& databaseWrapper);
};
