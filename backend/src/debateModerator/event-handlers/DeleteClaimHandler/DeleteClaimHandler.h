#pragma once

#include "debate_event.pb.h"
#include "../../../utils/DebateWrapper.h"

class DeleteClaimHandler {
public:
    static void DeleteCurrentStatement(const int& user_id, DebateWrapper& debateWrapper);
    static void DeleteChildClaim(const int& claimId, const int& user_id, DebateWrapper& debateWrapper);
    // Whether `user_id` may delete claim `claimId`: they entered it, and
    // nobody else has answered it, challenged a step to or from it, or taken
    // a position on it (utils/DebateLock.h). Their reply is part of the
    // argument then; deleting it would erase what they answered.
    static bool MayDelete(int claimId, int user_id, DebateWrapper& debateWrapper);
};
