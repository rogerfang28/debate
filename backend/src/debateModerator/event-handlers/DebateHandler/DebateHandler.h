#pragma once

#include <string>
#include "../../../utils/DebateWrapper.h"

class DebateHandler {
public:
    static void AddDebate(const std::string& debate_topic, const std::string& user, DebateWrapper& debateWrapper);
    // Returns the new debate's id, or -1 when none was made.
    static int AddDebate(const std::string& debate_topic, const int& user_id, DebateWrapper& debateWrapper,
                          int voice_id = 0, const debate::Source* source = nullptr,
                          const std::string& debate_name = std::string());
    static void DeleteDebate(const int& debate_id, const int& user_id, DebateWrapper& debateWrapper);
    static void ClearDebates(const int& user_id, DebateWrapper& debateWrapper);
    static void JoinDebateAsMember(const int& debate_id, const int& user_id, DebateWrapper& debateWrapper);
    static void LeaveDebate(const int& debate_id, const int& user_id, DebateWrapper& debateWrapper, DatabaseWrapper& dbWrapper);
};
