#include "DeleteClaimHandler.h"
#include "user.pb.h"
#include "../../../utils/Log.h"
#include "../../../utils/DebateLock.h"
#include "../../buildResponse/debatePageResponse/BuildCollection.h"

bool DeleteClaimHandler::MayDelete(int claimId, int user_id, DebateWrapper& debateWrapper) {
    const debate::Claim claim = debateWrapper.getClaimById(claimId);
    if (claim.id() == 0 || user_id <= 0 || claim.creator_id() != user_id) {
        Log::warn("[DeleteClaim] User " + std::to_string(user_id) + " may not delete claim " +
                  std::to_string(claimId) + ": they didn't enter it.");
        return false;
    }
    const debate::Collection collection = BuildCollection::BuildForDebateAndUsers(
        claim.debate_id(), debateWrapper.findUsersInDebate(claim.debate_id()), debateWrapper);
    if (debate_lock::OthersTouchedClaim(collection, debateWrapper.getMovesForDebate(claim.debate_id()), claimId, user_id)) {
        Log::warn("[DeleteClaim] Claim " + std::to_string(claimId) + " has others' replies or positions; not deleted.");
        return false;
    }
    return true;
}

void DeleteClaimHandler::DeleteCurrentStatement(const int& user_id, DebateWrapper& debateWrapper) {
    // Get the current user to find their current claim
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    int currentClaimId = userProto.engagement().debating_info().current_claim().id();
    
    Log::debug("[DeleteCurrentStatement] Deleting claim " + std::to_string(currentClaimId) + " for user: " + std::to_string(user_id));
    
    if (!MayDelete(currentClaimId, user_id, debateWrapper)) return;
    debateWrapper.deleteClaim(currentClaimId);
}

void DeleteClaimHandler::DeleteChildClaim(const int& claimId, const int& user_id, DebateWrapper& debateWrapper) {
    if (!MayDelete(claimId, user_id, debateWrapper)) return;
    debateWrapper.deleteClaim(claimId);
}
