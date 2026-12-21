#include "DebateHandler.h"
#include <iostream>
#include "debate.pb.h"
#include "../../../database/debate/DatabaseWrapper.h"
#include "../../../utils/pathUtils.h"
#include "../../../utils/Log.h"

int DebateHandler::AddDebate(const std::string& debateTopic, const int& user_id, DebateWrapper& debateWrapper,
                              int voice_id, const debate::Source* source, const std::string& debate_name) {

    Log::debug("[AddDebateHandler] AddDebate called for user: "
              + std::to_string(user_id) + ", topic: " + debateTopic);

    // A debate needs a main claim. An empty create is also what a visitor's
    // "Start a debate" replays after signing in: it lands them on the home
    // page, at the form, with nothing made yet.
    if (debateTopic.find_first_not_of(" \t\r\n") == std::string::npos) {
        Log::info("[AddDebateHandler] Empty topic; no debate created.");
        return -1;
    }

    return debateWrapper.initNewDebate(debateTopic, user_id, voice_id, source, debate_name);
}


void DebateHandler::DeleteDebate(const int& debate_id, const int& user_id, DebateWrapper& debateWrapper) {
    Log::debug("[DeleteDebateHandler] DeleteDebate called for user: " + std::to_string(user_id) + ", debate ID: " + std::to_string(debate_id));

    debateWrapper.deleteDebate(debate_id, user_id);
}

void DebateHandler::ClearDebates(const int& user_id, DebateWrapper& debateWrapper) {
    Log::debug("[ClearDebatesHandler] ClearDebates called for user: " + std::to_string(user_id));

    debateWrapper.deleteAllDebates(user_id);
}

void DebateHandler::JoinDebateAsMember(const int& debate_id, const int& user_id, DebateWrapper& debateWrapper) {
    Log::debug("[JoinDebateAsMemberHandler] JoinDebateAsMember called for user: " + std::to_string(user_id) + ", debate ID: " + std::to_string(debate_id));

    // add user as member to debate
    // not implemented yet
    debateWrapper.addMemberToDebate(debate_id, user_id);
}

void DebateHandler::LeaveDebate(const int& debate_id, const int& user_id, DebateWrapper& debateWrapper, DatabaseWrapper& dbWrapper) {
    Log::debug("[LeaveDebateHandler] LeaveDebate called for user: " + std::to_string(user_id) + ", debate ID: " + std::to_string(debate_id));
    // remove user as member of debate
    dbWrapper.debateMembers.removeMember(debate_id, user_id);
}