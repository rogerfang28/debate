#include "ClientMessageParser.h"
#include <string>
#include <iostream>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include "client_message.pb.h"
#include "debate_event.pb.h"
#include "HomePageEventParser/HomePageEventParser.h"
#include "DebatePageEventParser/DebatePageEventParser.h"
#include "ErrorPageEventParser/ErrorPageEventParser.h"
#include "LoginPageEventParser/LoginPageEventParser.h"
#include "DuelEventParser.h"
#include "../../utils/Log.h"
#include "../utils/parseCookie.h"

debate_event::DebateEvent ClientMessageParser::parseMessage(const client_message::ClientMessage& message, const int& user_id) {
    debate_event::DebateEvent event;
    timestampEvent(event);

    // check to see if there is nothing actually happening, like nothing clicked, it's basically no event
    // this happens when they are just loading the page, not clicking and stuff
    if (message.component_id().empty() && message.event_type().empty()) {
        event.set_type(debate_event::NONE);
        return event;
    }

    event.mutable_user()->set_user_id(user_id); 
    // This should work even though the event for login wouldn't be able 
    // to process the event yet, because the frontened sends 2 separate messages
    // one for the login event, and one none event to load the page after login
    event.mutable_user()->set_is_logged_in(user_id != 0); // 0 is not logged in

    const std::string& componentId = message.component_id();
    const std::string& eventType = message.event_type();
    const std::string& pageId = message.page_data().page_id();
    
    Log::debug("\n--- Translating ClientMessage to DebateEvent ---");
    Log::debug("  Page ID: " + pageId);
    Log::debug("  Component ID: " + componentId);
    Log::debug("  Event Type: " + eventType);
    
    // The header and the sign-in modal are on every page, so their buttons
    // mean the same thing whichever page sent them: one parser for all.
    if (LoginPageEventParser::IsSessionComponent(componentId)) {
        event = LoginPageEventParser::ParseLoginPageEvent(componentId, eventType, message);
    }
    // The theme toggle, on every page's header: setTheme_<name>.
    else if (componentId.rfind("setTheme_", 0) == 0 && eventType == "onClick") {
        event.set_type(debate_event::SET_THEME);
        event.mutable_set_theme()->set_theme(componentId.substr(std::string("setTheme_").size()));
    }
    // Feedback, from any page: openFeedback_<where> (the footer, the account
    // menu, the Brief), the form's Send (or Ctrl+Enter in its box) and
    // Close, and the admin's feedbackDone_<id> on the Activity view.
    else if (componentId.rfind("openFeedback_", 0) == 0 && eventType == "onClick") {
        event.set_type(debate_event::FEEDBACK_OPEN);
    }
    else if (componentId == "feedbackCloseButton" && eventType == "onClick") {
        event.set_type(debate_event::FEEDBACK_CLOSE);
    }
    else if ((componentId == "feedbackSendButton" && eventType == "onClick") ||
             ((componentId == "feedbackText" || componentId == "feedbackEmail") && eventType == "onSubmit")) {
        event.set_type(debate_event::FEEDBACK_SEND);
        auto* f = event.mutable_send_feedback();
        for (const auto& comp : message.page_data().components()) {
            if (comp.id() == "feedbackText") f->set_text(comp.value());
            else if (comp.id() == "feedbackEmail") f->set_email(comp.value());
            else if (comp.id() == "clientWidth") f->set_width(std::atoi(comp.value().c_str()));
        }
    }
    else if (componentId.rfind("feedbackDone_", 0) == 0 && eventType == "onClick") {
        event.set_type(debate_event::FEEDBACK_DONE);
        event.mutable_explore_option()->set_value(componentId.substr(std::string("feedbackDone_").size()));
    }
    // The header's home tabs are on every page too; they mean the same
    // thing as on the home page.
    else if (componentId.rfind("homeTab_", 0) == 0) {
        event = HomePageEventParser::ParseHomePageEvent(componentId, eventType, message);
    }
    // A person's name is a link to their profile wherever it is shown: the
    // claim inspector on a debate page, the header on every page.
    else if (componentId.rfind("openProfile_", 0) == 0) {
        event = HomePageEventParser::ParseHomePageEvent(componentId, eventType, message);
    }
    // The header menu's Settings, on every page too.
    else if (componentId == "menuSettings") {
        event = HomePageEventParser::ParseHomePageEvent(componentId, eventType, message);
    }
    // Opening a debate on its Brief works from any page: a shared /debate/<id>
    // link sends openBrief_link_<id> from wherever the visitor was.
    else if (componentId.rfind("openBrief_", 0) == 0) {
        event = HomePageEventParser::ParseHomePageEvent(componentId, eventType, message);
    }
    // So does a /debate/<id>/claim/<id> link: openFocus_link_<debate>_<claim>.
    else if (componentId.rfind("openFocus_", 0) == 0) {
        event = HomePageEventParser::ParseHomePageEvent(componentId, eventType, message);
    }
    // The buttons of a 1v1 match.
    else if (duel_events::IsDuelComponent(componentId)) {
        event = duel_events::Parse(componentId, eventType, message);
    }
    // Route based on page_id and delegate to specific parsers
    else if (pageId == "home") {
        event = HomePageEventParser::ParseHomePageEvent(componentId, eventType, message);
    } else if (pageId == "debate") {
        event = DebatePageEventParser::ParseDebatePageEvent(componentId, eventType, user_id, message);
    } else if (pageId == "error") {
        event = ErrorPageEventParser::ParseErrorPageEvent(componentId, eventType, user_id, message);
    } else if (pageId == "login") {
        event = LoginPageEventParser::ParseLoginPageEvent(componentId, eventType, message);
    }
    else {
        Log::error("Unknown page ID: " + pageId);
        event.set_type(debate_event::EVENT_KIND_UNSPECIFIED);
    }
    
    return event;
}

void ClientMessageParser::timestampEvent(debate_event::DebateEvent& event) {
    auto* timestamp = event.mutable_occurred_at();
    auto now = std::chrono::system_clock::now();
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    timestamp->set_seconds(seconds);
}

