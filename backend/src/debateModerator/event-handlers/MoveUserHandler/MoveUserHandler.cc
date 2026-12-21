#include "MoveUserHandler.h"
#include "user.pb.h"
#include "user_engagement.pb.h"
#include "../../../utils/Log.h"
#include "../../../utils/pathUtils.h"
#include <iostream>
#include <vector>

bool MoveUserHandler::EnterDebate(const int& debateId, const int& user_id, DebateWrapper& debateWrapper) {
    Log::debug("[EnterDebate] User " + std::to_string(user_id) + " entering debate with id: " + std::to_string(debateId));

    // A debate that doesn't exist (a mistyped or old shared link) parses as an
    // empty message, which used to "enter" a debate with no root. Leave the
    // user where they were instead.
    std::vector<uint8_t> debateData = debateWrapper.getDebateProtobuf(debateId);
    debate::Debate debateProto;
    if (debateData.empty() ||
        !debateProto.ParseFromArray(debateData.data(), static_cast<int>(debateData.size())) ||
        debateProto.root_claim_id() <= 0) {
        Log::warn("[EnterDebate] No debate with ID " + std::to_string(debateId) + "; staying put");
        return false;
    }
    resetOngoingActivities(user_id, debateWrapper);
    int rootClaimId = debateProto.root_claim_id();

    debateWrapper.moveUserToClaim(user_id, rootClaimId);

    // change some info in the user protobuf
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    userProto.mutable_engagement()->mutable_debating_info()->set_is_challenge(false);
    userProto.mutable_engagement()->mutable_debating_info()->set_debate_id(debateId);
    userProto.mutable_engagement()->mutable_debating_info()->set_challenged_user_id(0);
    userProto.mutable_engagement()->mutable_debating_info()->set_challenger_user_id(0);
    userProto.mutable_engagement()->set_current_action(user_engagement::ACTION_DEBATING);
    userProto.mutable_current_scope()->set_scopetype(debate::FULL_DEBATE);
    userProto.mutable_current_scope()->mutable_full_debate()->set_debate_id(debateId);
    userProto.mutable_current_scope()->mutable_full_debate()->set_top_view(true);
    userProto.mutable_current_scope()->mutable_full_debate()->set_brief_view(false);
    userProto.mutable_current_scope()->mutable_full_debate()->set_focus_claim_id(0);
    userProto.mutable_current_scope()->mutable_full_debate()->set_focus_show_all(false);
    resetOngoingActivities(user_id, debateWrapper);

    // change the collection spec to be the current debate
    userProto.mutable_collection_spec()->set_debate_id(debateId);
    debateWrapper.updateUserProtobuf(user_id, userProto);

    return true;
}

bool MoveUserHandler::GoHome(const int& user_id, DebateWrapper& debateWrapper) {
    resetOngoingActivities(user_id, debateWrapper);
    Log::debug("[GoHome] User " + std::to_string(user_id) + " going home");
    
    try { 
        // Get current user protobuf
        user::User userProto = debateWrapper.getUserProtobuf(user_id);
        
        userProto.mutable_engagement()->set_current_action(user_engagement::ACTION_HOME);
        // set home info
        userProto.mutable_engagement()->mutable_home_info();
        
        // fill info for home page engagement
        // user_engagement::DebateList debate_list = debateWrapper.FillUserDebateList(user_id);

        debateWrapper.updateUserProtobuf(user_id, userProto);
        
        return true;
    } catch (const std::exception& e) {
        Log::error("[GoHome][ERR] Exception: " + std::string(e.what()));
        return false;
    }
}

void MoveUserHandler::GoToClaim(const int& claim_id, const int& user_id, DebateWrapper& debateWrapper) {
    resetOngoingActivities(user_id, debateWrapper);
    Log::debug("[GoToClaim] User " + std::to_string(user_id) + " going to claim with id: " + std::to_string(claim_id));
    // update information based on the claim
    // get the user from the database
    // update the current claim id to claim_id
    // save back to database;
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    userProto.mutable_engagement()->mutable_debating_info()->mutable_current_claim()->set_id(claim_id);
    userProto.mutable_engagement()->mutable_debating_info()->set_selected_link_id(0);
    // change scope
    userProto.mutable_current_scope()->mutable_single_claim()->set_current_claim_id(claim_id);
    debateWrapper.updateUserProtobuf(user_id, userProto);
}

void MoveUserHandler::SelectClaim(const int& claim_id, const int& user_id, DebateWrapper& debateWrapper) {
    Log::debug("[SelectClaim] User " + std::to_string(user_id) + " selecting claim id: " + std::to_string(claim_id));
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    // Only update current_claim -- current_scope is intentionally untouched
    // so this never navigates away from whatever page the user is on.
    userProto.mutable_engagement()->mutable_debating_info()->mutable_current_claim()->set_id(claim_id);
    // A claim selection ends any argument selection: the panel shows one thing.
    userProto.mutable_engagement()->mutable_debating_info()->set_selected_link_id(0);
    debateWrapper.updateUserProtobuf(user_id, userProto);
}

void MoveUserHandler::SelectLink(const int& link_id, const int& user_id, DebateWrapper& debateWrapper) {
    Log::debug("[SelectLink] User " + std::to_string(user_id) + " selecting link id: " + std::to_string(link_id));
    const debate::Relationship rel = debateWrapper.getLinkById(link_id);
    if (rel.id() == 0) {
        Log::warn("[SelectLink] Link " + std::to_string(link_id) + " not found; nothing selected");
        return;
    }
    // The claim this argument is FOR (or, for an undercut, the claim the
    // attacked argument was for). Focusing it means the links the panel and
    // the challenge modal read -- the links under the current claim -- always
    // include the selected one.
    const int focusClaimId = rel.to_case() == debate::Relationship::kToClaimId
        ? rel.to_claim_id() : rel.link().connect_to();
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    auto* debating = userProto.mutable_engagement()->mutable_debating_info();
    if (focusClaimId > 0) {
        debating->mutable_current_claim()->set_id(focusClaimId);
    }
    debating->set_selected_link_id(rel.id());  // the RELATION id, whichever row was clicked
    debateWrapper.updateUserProtobuf(user_id, userProto);
}

// this function should be not called later, since vr can just call go to claim with claim id
void MoveUserHandler::GoToParentClaim(const int& user_id, DebateWrapper& debateWrapper) {
    resetOngoingActivities(user_id, debateWrapper);
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    int currentClaimId = userProto.engagement().debating_info().current_claim().id();
    // find parent claim
    debate::Claim parentClaim = debateWrapper.findClaimParent(currentClaimId);
    // use go to claim handler to go to parent claim
    GoToClaim(parentClaim.id(), user_id, debateWrapper);
}

void MoveUserHandler::GoToChallenge(const int& claim_id, const int& user_id, DebateWrapper& debateWrapper) {
    Log::debug("[GoToChallenge] User " + std::to_string(user_id) + " going to claim id: " + std::to_string(claim_id));
    GoToClaim(claim_id, user_id, debateWrapper);
}

void MoveUserHandler::GoToParentClaimOfDebate(const int& user_id, DebateWrapper& debateWrapper) {
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    int currentClaimId = userProto.engagement().debating_info().current_claim().id();

    Log::debug("[GoToParentClaimOfDebate] User " + std::to_string(user_id) + " going to parent claim from current claim id: " + std::to_string(currentClaimId));

    int challengedClaimId = -1;
    debate::Relationship::Link outgoingChallenge = debateWrapper.findOutgoingChallengeLink(currentClaimId).link();
    if (outgoingChallenge.link_type() == debate::LinkType::CHALLENGE) {
        challengedClaimId = outgoingChallenge.connect_to();
        Log::debug("[GoToParentClaimOfDebate] Found CHALLENGE link id: " + std::to_string(outgoingChallenge.id()) + " from claim " + std::to_string(currentClaimId) + " to challenged claim " + std::to_string(challengedClaimId));
    }

    if (challengedClaimId != -1) {
        GoToClaim(challengedClaimId, user_id, debateWrapper);
        Log::debug("[GoToParentClaimOfDebate] Now going to challenged claim id: " + std::to_string(challengedClaimId));
        resetOngoingActivities(user_id, debateWrapper);
        return;
    }
    Log::warn("[GoToParentClaimOfDebate] No outgoing CHALLENGE link found from current claim id: " + std::to_string(currentClaimId));
    resetOngoingActivities(user_id, debateWrapper);
}

void MoveUserHandler::GoToOverview(const int& user_id, DebateWrapper& debateWrapper) {
    resetOngoingActivities(user_id, debateWrapper);
    Log::debug("[GoToOverview] User " + std::to_string(user_id) + " switching to debate overview");

    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    userProto.mutable_engagement()->set_current_action(user_engagement::ACTION_DEBATING);
    userProto.mutable_current_scope()->set_scopetype(debate::FULL_DEBATE);

    const int debateId = userProto.engagement().debating_info().debate_id();
    if (debateId > 0) {
        userProto.mutable_current_scope()->mutable_full_debate()->set_debate_id(debateId);
    }
    userProto.mutable_current_scope()->mutable_full_debate()->set_top_view(true);
    userProto.mutable_current_scope()->mutable_full_debate()->set_brief_view(false);

    debateWrapper.updateUserProtobuf(user_id, userProto);
}

void MoveUserHandler::GoToFullDebateView(const int& user_id, DebateWrapper& debateWrapper) {
    resetOngoingActivities(user_id, debateWrapper);
    Log::debug("[GoToFullDebateView] User " + std::to_string(user_id) + " returning to full debate view");

    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    userProto.mutable_engagement()->set_current_action(user_engagement::ACTION_DEBATING);
    userProto.mutable_current_scope()->set_scopetype(debate::FULL_DEBATE);

    const int debateId = userProto.engagement().debating_info().debate_id();
    if (debateId > 0) {
        userProto.mutable_current_scope()->mutable_full_debate()->set_debate_id(debateId);
    }
    userProto.mutable_current_scope()->mutable_full_debate()->set_top_view(false);
    userProto.mutable_current_scope()->mutable_full_debate()->set_brief_view(false);

    debateWrapper.updateUserProtobuf(user_id, userProto);
}

void MoveUserHandler::resetOngoingActivities(const int& user_id, DebateWrapper& debateWrapper) {
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    // reset connecting info
    userProto.mutable_engagement()->mutable_debating_info()->mutable_connecting_info()->set_connecting(false);
    userProto.mutable_engagement()->mutable_debating_info()->mutable_connecting_info()->set_from_claim_id(0);
    userProto.mutable_engagement()->mutable_debating_info()->mutable_connecting_info()->set_to_claim_id(0);
    userProto.mutable_engagement()->mutable_debating_info()->mutable_connecting_info()->set_opened_connect_modal(false);
    
    // reset challenging info
    userProto.mutable_engagement()->mutable_debating_info()->mutable_current_debate_action()->set_action_type(user_engagement::DebatingInfo::CurrentDebateAction::VIEWING_CLAIM);
    userProto.mutable_engagement()->mutable_debating_info()->mutable_challenging_info()->clear_claim_ids();
    userProto.mutable_engagement()->mutable_debating_info()->mutable_challenging_info()->clear_link_ids();
    userProto.mutable_engagement()->mutable_debating_info()->mutable_challenging_info()->set_challenge_sentence("");
    userProto.mutable_engagement()->mutable_debating_info()->mutable_challenging_info()->set_opened_challenge_modal(false);
    
    debateWrapper.updateUserProtobuf(user_id, userProto);
}