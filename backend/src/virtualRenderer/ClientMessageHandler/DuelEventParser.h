#pragma once
// The buttons of a 1v1 match page (DuelView). Every id ends in
// _<debate id>_<turns played when the page was drawn>:
//   duelJoin_<debate>            duelConcede_<debate>_<turn>
//   duelPick_<option>_<d>_<t>    duelStop_<debate>_<turn>
//   duelSend_<claim|step>_<d>_<t>

#include <cstdlib>
#include <string>
#include <vector>

#include "client_message.pb.h"
#include "debate_event.pb.h"

namespace duel_events {

inline bool IsDuelComponent(const std::string& id) { return id.rfind("duel", 0) == 0; }

inline debate_event::DebateEvent Parse(const std::string& componentId, const std::string& eventType,
                                       const client_message::ClientMessage& message) {
    debate_event::DebateEvent event;
    // Enter in one of the boxes sends nothing: a move can't be taken back.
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
    if (what == "duelJoin" && parts.size() == 2) {
        event.set_type(debate_event::DUEL_JOIN);
        action.set_debate_id(number(1));
        action.set_invite_code(value("duelInvite"));
    } else if (what == "duelPick" && parts.size() == 4) {
        event.set_type(debate_event::DUEL_PICK);
        action.set_option(parts[1] == "back" ? "" : parts[1]);
        action.set_debate_id(number(2));
        action.set_turn(number(3));
    } else if (what == "duelSend" && parts.size() == 4) {
        event.set_type(debate_event::DUEL_CHALLENGE);
        action.set_on_step(parts[1] == "step");
        action.set_debate_id(number(2));
        action.set_turn(number(3));
        const std::string tail = componentId.substr(what.size());
        action.set_claim(value("duelClaim" + tail));
        action.set_description(value("duelWhy" + tail));
        action.set_source_url(value("duelLink" + tail));
        action.set_source_excerpt(value("duelQuote" + tail));
    } else if ((what == "duelConcede" || what == "duelStop") && parts.size() == 3) {
        event.set_type(what == "duelConcede" ? debate_event::DUEL_CONCEDE : debate_event::DUEL_STOP);
        action.set_debate_id(number(1));
        action.set_turn(number(2));
    } else {
        return event;
    }
    *event.mutable_duel_action() = action;
    return event;
}

}  // namespace duel_events
