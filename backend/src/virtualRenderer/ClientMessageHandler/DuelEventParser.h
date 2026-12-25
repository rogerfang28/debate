#pragma once
// The buttons of a 1v1 match's box (DuelView); the moves themselves are the
// debate page's own buttons. Every press but Join ends in
// _<debate id>_<duel::Version when the page was drawn>:
//   duelJoin_<debate>
//   duelPick_stop_0_<d>_<v>               open the "no further challenge"
//                                         confirm (duelPick_back_... closes it)
//   duelRemove_<draft>_<d>_<v>            take a move out of the turn
//   duelEnd_<d>_<v>                       end the turn
//   duelStop_<d>_<v>                      no further challenge

#include <cstdlib>
#include <string>
#include <vector>

#include "client_message.pb.h"
#include "debate_event.pb.h"
#include "../../utils/Duel.h"

namespace duel_events {

inline bool IsDuelComponent(const std::string& id) { return id.rfind("duel", 0) == 0; }

inline debate_event::DebateEvent Parse(const std::string& componentId, const std::string& eventType,
                                       const client_message::ClientMessage& message) {
    debate_event::DebateEvent event;
    // Enter in one of the boxes sends nothing: only the buttons do.
    event.set_type(debate_event::NONE);
    if (eventType != "onClick") return event;

    std::vector<std::string> parts;
    for (size_t at = 0; at <= componentId.size();) {
        const size_t next = componentId.find('_', at);
        parts.push_back(componentId.substr(at, next == std::string::npos ? std::string::npos : next - at));
        if (next == std::string::npos) break;
        at = next + 1;
    }
    auto value = [&](const std::string& id) {
        for (const auto& c : message.page_data().components()) {
            if (c.id() == id) return c.value();
        }
        return std::string();
    };
    auto number = [&](size_t i) { return i < parts.size() ? std::atoi(parts[i].c_str()) : 0; };
    debate_event::DuelAction action;
    const std::string& what = parts[0];
    // The last two parts of every press but Join: the debate and the version.
    auto tail = [&] {
        action.set_debate_id(number(parts.size() - 2));
        action.set_turn(number(parts.size() - 1));
    };
    if (what == "duelJoin" && parts.size() == 2) {
        event.set_type(debate_event::DUEL_JOIN);
        action.set_debate_id(number(1));
        action.set_invite_code(value("duelInvite"));
    } else if (what == "duelPick" && parts.size() == 5) {
        event.set_type(debate_event::DUEL_PICK);
        action.set_option(parts[1] == "back" ? "" : parts[1]);
        tail();
    } else if (what == "duelRemove" && parts.size() == 4) {
        event.set_type(debate_event::DUEL_UNDRAFT);
        action.set_draft_id(number(1));
        tail();
    } else if (what == "duelEnd" && parts.size() == 3) {
        event.set_type(debate_event::DUEL_END_TURN);
        tail();
    } else if (what == "duelStop" && parts.size() == 3) {
        event.set_type(debate_event::DUEL_STOP);
        tail();
    } else if (what == "duelConcede" && parts.size() == 3) {
        // Concede debate, after the page's own confirm.
        event.set_type(debate_event::DUEL_CONCEDE);
        tail();
    } else if (what == "duelSettings" && parts.size() == 2) {
        event.set_type(debate_event::DUEL_SETTINGS);
        action.set_debate_id(number(1));
        action.set_turn_seconds(duel::ChoiceValue(duel::TimeChoices(), value("duelSetTime")));
        action.set_timeout_passes(duel::ChoiceValue(duel::TimeoutChoices(), value("duelSetTimeout")) != 0);
        action.set_answers_optional(duel::ChoiceValue(duel::AnswerChoices(), value("duelSetAnswers")) != 0);
        action.set_challenges_per_turn(static_cast<int32_t>(duel::ChoiceValue(duel::CapChoices(), value("duelSetCap"))));
        action.set_turn_limit(static_cast<int32_t>(duel::ChoiceValue(duel::LimitChoices(), value("duelSetLimit"))));
        action.set_defender_first(duel::ChoiceValue(duel::FirstChoices(), value("duelSetFirst")) != 0);
    } else {
        return event;
    }
    *event.mutable_duel_action() = action;
    return event;
}

}  // namespace duel_events
