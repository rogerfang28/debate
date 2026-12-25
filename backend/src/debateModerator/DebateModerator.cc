// should take in debate event protobuf and handle it and give back information
#include "DebateModerator.h"
#include "../utils/Themes.h"
#include "debate.pb.h"
// #include "debate_list.pb.h"
#include "user.pb.h"
#include "../utils/pathUtils.h"
#include "../moveLog/MoveLogger.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <functional>
// add claim
#include "event-handlers/AddClaimHandler/AddClaimHandler.h"
// debate management
#include "event-handlers/DebateHandler/DebateHandler.h"

// move user
#include "event-handlers/MoveUserHandler/MoveUserHandler.h"
// delete claims
#include "event-handlers/DeleteClaimHandler/DeleteClaimHandler.h"

// edit claims
#include "event-handlers/EditClaimHandler/EditClaimHandler.h"

// connect claims
#include "event-handlers/ConnectClaimsHandler/ConnectClaimsHandler.h"

// challenge
#include "event-handlers/ChallengeHandler/ChallengeHandler.h"

// modify claim
#include "event-handlers/ModifyClaimHandler/ModifyClaimHandler.h"

#include "event-handlers/EndorseHandler/EndorseHandler.h"
#include "../moveLog/MoveBackfill.h"
#include "event-handlers/ChatHandler/ChatHandler.h"
#include "event-handlers/BriefHandler/BriefHandler.h"
#include "event-handlers/AiAuthorHandler/AiAuthorHandler.h"
#include "event-handlers/TutorialHandler/TutorialHandler.h"
#include "event-handlers/ImportHandler/ImportHandler.h"
#include "event-handlers/DuelHandler/DuelHandler.h"
#include "../utils/Duel.h"

#include "buildResponse/homePageResponse/HomePageResponseGenerator.h"
#include "buildResponse/debatePageResponse/DebatePageResponseGenerator.h"
#include "../utils/Log.h"
#include "../utils/DemoMode.h"
#include "../utils/AnonymousUser.h"
#include "../utils/SiteSwitches.h"
#include "../utils/UsernamePolicy.h"
#include "../utils/AiAvailability.h"
#include "../utils/Admins.h"
#include <cctype>
#include <cstring>
#include <ctime>

namespace {
// A source's picture is kept only as a web address: the page shows it in an
// <img>, so anything else (a data: or javascript: link, a local path) is
// dropped rather than stored. Trimmed, and capped like any sane URL.
std::string SourceImageLink(std::string url) {
    const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    url.erase(url.begin(), std::find_if(url.begin(), url.end(), notSpace));
    url.erase(std::find_if(url.rbegin(), url.rend(), notSpace).base(), url.end());
    auto startsWith = [&](const char* prefix) {
        const size_t n = std::strlen(prefix);
        if (url.size() < n) return false;
        for (size_t i = 0; i < n; ++i) {
            if (std::tolower(static_cast<unsigned char>(url[i])) != prefix[i]) return false;
        }
        return true;
    };
    if (url.size() > 2048 || !(startsWith("https://") || startsWith("http://"))) return std::string();
    return url;
}

bool isViewerBlockedEvent(debate_event::EventType type) {
    switch (type) {
        case debate_event::CREATE_DEBATE:
        case debate_event::CLEAR_DEBATES:
        case debate_event::DELETE_DEBATE:
        case debate_event::LEAVE_DEBATE:
        case debate_event::OPEN_ADD_CHILD_CLAIM:
        case debate_event::CLOSE_ADD_CHILD_CLAIM:
        case debate_event::ADD_CHILD_CLAIM:
        case debate_event::DELETE_CURRENT_STATEMENT:
        case debate_event::DELETE_CHILD_CLAIM:
        case debate_event::START_EDIT_CLAIM_DESCRIPTION:
        case debate_event::SUBMIT_EDIT_CLAIM_DESCRIPTION:
        case debate_event::CANCEL_EDIT_CLAIM_DESCRIPTION:
        case debate_event::START_EDIT_CLAIM:
        case debate_event::SUBMIT_EDIT_CLAIM:
        case debate_event::CANCEL_EDIT_CLAIM:
        case debate_event::CONNECT_FROM_CLAIM:
        case debate_event::CONNECT_TO_CLAIM:
        case debate_event::SUBMIT_CONNECT_CLAIMS:
        case debate_event::CANCEL_CONNECT_CLAIMS:
        case debate_event::DELETE_LINK:
        case debate_event::START_CHALLENGE_CLAIM:
        case debate_event::ADD_CLAIM_TO_BE_CHALLENGED:
        case debate_event::ADD_LINK_TO_BE_CHALLENGED:
        case debate_event::SUBMIT_CHALLENGE_CLAIM:
        case debate_event::CONCEDE_CHALLENGE:
        case debate_event::OPEN_CONCEDE_CHALLENGE:
        case debate_event::ENDORSE_CLAIM:
        case debate_event::UNENDORSE_CLAIM:
        case debate_event::DISAGREE_CLAIM:
        case debate_event::CANCEL_CHALLENGE_CLAIM:
        case debate_event::OPEN_ADD_CHALLENGE:
        case debate_event::CLOSE_ADD_CHALLENGE:
        case debate_event::REMOVE_CLAIM_TO_BE_CHALLENGED:
        case debate_event::REMOVE_LINK_TO_BE_CHALLENGED:
        case debate_event::DELETE_CHALLENGE:
        case debate_event::START_MODIFICATION_OF_CLAIM:
        case debate_event::SUBMIT_MODIFICATION_OF_CLAIM:
        case debate_event::CANCEL_MODIFICATION_OF_CLAIM:
        case debate_event::IMPORT_PUBLISH:
        case debate_event::DUEL_JOIN:
        case debate_event::DUEL_PICK:
        case debate_event::DUEL_CHALLENGE:
        case debate_event::DUEL_CONCEDE:
        case debate_event::DUEL_STOP:
            return true;
        default:
            return false;
    }
}

// The presses a 1v1 match decides on (DuelHandler::Ordinary): every ordinary
// change to a debate, and the model's work on one. What makes a new debate, or deletes one
// (DebateWrapper::deleteDebate has its own rule for a match), is not here.
bool isClosedInDuel(debate_event::EventType type) {
    switch (type) {
        case debate_event::CREATE_DEBATE:
        case debate_event::CLEAR_DEBATES:
        case debate_event::DELETE_DEBATE:
        case debate_event::IMPORT_PUBLISH:
            return false;
        case debate_event::JOIN_DEBATE:
        case debate_event::ASK_CHAT:
        case debate_event::GENERATE_BRIEF:
            return true;
        default:
            return isViewerBlockedEvent(type) && !DuelHandler::IsDuelEvent(type);
    }
}

// The admin-only presses (utils/Admins.h): importing a whole debate, and
// the activity log.
bool isAdminEvent(debate_event::EventType type) {
    switch (type) {
        case debate_event::IMPORT_OPEN:
        case debate_event::IMPORT_PREVIEW:
        case debate_event::IMPORT_PUBLISH:
        case debate_event::IMPORT_CLOSE:
        case debate_event::ACTIVITY_OPEN:
        case debate_event::ACTIVITY_CLOSE:
        case debate_event::ACTIVITY_FILTER:
        case debate_event::FEEDBACK_DONE:
            return true;
        default:
            return false;
    }
}

// What an anonymous visitor may not do, on top of everything a read-only
// viewer may not do: join a debate (membership is a change), and the two
// things that write a whole debate (AI generation, a walkthrough -- the
// walkthrough replays a scenario as the viewer, every step of which would be
// blocked anyway). Reading, moving around, the Brief, and the chat stay open:
// none of them changes a debate.
bool isAnonymousBlockedEvent(debate_event::EventType type) {
    if (isViewerBlockedEvent(type)) {
        return true;
    }
    switch (type) {
        case debate_event::JOIN_DEBATE:
        case debate_event::GENERATE_DEBATE:
        case debate_event::OPEN_CREATE_DEBATE:
        case debate_event::START_TUTORIAL:
        case debate_event::TUTORIAL_NEXT:
            return true;
        default:
            return false;
    }
}

// The presses that change a debate's content. A signed-in user who is not yet
// a member of the debate they are in becomes one with the first of these:
// membership is implicit, there is no Join button. (Opening a dialog or
// cancelling one is not taking part; this is the list of what is.)
bool isContributionEvent(debate_event::EventType type) {
    switch (type) {
        case debate_event::ADD_CHILD_CLAIM:
        case debate_event::DELETE_CURRENT_STATEMENT:
        case debate_event::DELETE_CHILD_CLAIM:
        case debate_event::SUBMIT_EDIT_CLAIM_DESCRIPTION:
        case debate_event::SUBMIT_EDIT_CLAIM:
        case debate_event::SUBMIT_CONNECT_CLAIMS:
        case debate_event::DELETE_LINK:
        case debate_event::SUBMIT_CHALLENGE_CLAIM:
        case debate_event::CONCEDE_CHALLENGE:
        case debate_event::ENDORSE_CLAIM:
        case debate_event::UNENDORSE_CLAIM:
        case debate_event::DISAGREE_CLAIM:
        case debate_event::DELETE_CHALLENGE:
        case debate_event::SUBMIT_MODIFICATION_OF_CLAIM:
            return true;
        default:
            return false;
    }
}

// Events that only move a reader around, or touch their own record (chat,
// sign-in, the Brief's words): no debate's claims, links, moves or members
// change. Every other event clears the home shelf's cached cards.
bool leavesDebatesUnchanged(debate_event::EventType type) {
    switch (type) {
        case debate_event::EVENT_KIND_UNSPECIFIED:
        case debate_event::NONE:
        case debate_event::LOGIN:
        case debate_event::LOGOUT:
        case debate_event::GO_HOME:
        case debate_event::SET_THEME:
        case debate_event::FEEDBACK_OPEN:
        case debate_event::FEEDBACK_CLOSE:
        case debate_event::FEEDBACK_SEND:
        case debate_event::FEEDBACK_DONE:
        case debate_event::CREATE_DRAFT:
        case debate_event::ENTER_DEBATE:
        case debate_event::OPEN_DEBATE_BRIEF:
        case debate_event::OPEN_DEBATE_CLAIM:
        case debate_event::GO_TO_HOME_TAB:
        case debate_event::EXPLORE_SEARCH:
        case debate_event::EXPLORE_FILTER:
        case debate_event::EXPLORE_SORT:
        case debate_event::EXPLORE_MODE:
        case debate_event::PEOPLE_SEARCH:
        case debate_event::PROFILE_TAB:
        case debate_event::CONNECT_GOOGLE:
        case debate_event::GO_TO_PARENT:
        case debate_event::GO_TO_CLAIM:
        case debate_event::SELECT_CLAIM:
        case debate_event::SELECT_LINK:
        case debate_event::GO_TO_CHALLENGE:
        case debate_event::GO_TO_CHALLENGED_PARENT_CLAIM:
        case debate_event::GO_TO_OVERVIEW:
        case debate_event::GO_TO_FULL_DEBATE_VIEW:
        case debate_event::GO_TO_BRIEF:
        case debate_event::GENERATE_BRIEF:
        case debate_event::OPEN_CLAIM_IN_DEBATE:
        case debate_event::FOCUS_CLAIM:
        case debate_event::FOCUS_SHOW_ALL:
        case debate_event::OPEN_DEBATE_FOCUS:
        case debate_event::ASK_CHAT:
        case debate_event::CLEAR_CHAT:
        case debate_event::OPEN_SIGN_IN:
        case debate_event::CLOSE_SIGN_IN:
        case debate_event::DISMISS_AI_NOTICE:
        case debate_event::OPEN_PROFILE:
        case debate_event::PROFILE_PANEL:
        case debate_event::IMPORT_OPEN:
        case debate_event::IMPORT_PREVIEW:
        case debate_event::IMPORT_CLOSE:
        case debate_event::ACTIVITY_OPEN:
        case debate_event::ACTIVITY_CLOSE:
        case debate_event::ACTIVITY_FILTER:
            return true;
        default:
            return false;
    }
}

// Where a person is, as the address their page has (LayoutGenerator's
// PagePath and friends, in short): what feedback says it was sent from.
std::string feedbackPage(const user::User& u) {
    const user_engagement::UserEngagement& e = u.engagement();
    if (e.current_action() == user_engagement::ACTION_DEBATING) {
        return "/debate/" + std::to_string(e.debating_info().debate_id());
    }
    const user_engagement::HomeView& v = e.home_view();
    if (v.activity_open()) return "/ (admin Activity)";
    if (v.profile_user_id() > 0) return "/person/" + std::to_string(v.profile_user_id());
    if (v.create_open()) return "/new";
    if (v.home_tab() == "about") return "/about";
    if (v.home_tab() == "explore") return "/ (Explore)";
    return "/";
}

// Leaves whatever profile was open: the reader has chosen a tab, searched,
// or gone home.
void closeProfile(user_engagement::HomeView* view) {
    view->clear_profile_user_id();
    view->clear_profile_panel();
    view->clear_profile_error();
    view->clear_profile_draft();
    view->clear_import_open();
    view->clear_import_text();
    view->clear_import_preview();
    view->clear_activity_open();
    view->clear_activity_filter();
    view->clear_profile_tab();
}

// The home page's tabs and Explore's controls: go home, and remember the
// choice on the reader's engagement.home_view (it outlives a visit to a
// debate, so coming back finds the same tab and search).
void updateHomeView(const int& user_id, DebateWrapper& debateWrapper,
                    const std::function<void(user_engagement::HomeView*)>& change) {
    MoveUserHandler::GoHome(user_id, debateWrapper);
    user::User userProto = debateWrapper.getUserProtobuf(user_id);
    change(userProto.mutable_engagement()->mutable_home_view());
    debateWrapper.updateUserProtobuf(user_id, userProto);
}

bool isClaimMetaSectionBlockedEvent(debate_event::EventType type) {
    switch (type) {
        case debate_event::REPORT_CLAIM:
        case debate_event::GO_TO_HISTORY_OF_CURRENT_CLAIM:
            return true;
        default:
            return false;
    }
}
}

DebateModerator::DebateModerator(Database& usersDb)
    : globalDb(utils::getDatabasePath()),
      dbWrapper(globalDb, usersDb),
      debateWrapper(dbWrapper),
      accountService(dbWrapper, usersDb, globalDb),
      activityLog(dbWrapper, debateWrapper)
{
    dbWrapper.ensureAllTables();
    // Debates from before the move log get one written from their stored
    // statuses, once, so the page -- which renders from the log -- still
    // shows them. A debate with any move is left alone.
    MoveBackfill::BackfillAll(debateWrapper, dbWrapper);
    Log::info("[DebateModerator] Initialized.");
}

DebateModerator::~DebateModerator() {
    Log::info("[DebateModerator] Destroyed.");
}

// * main function to handle debate event requests
moderator_to_vr::ModeratorToVRMessage DebateModerator::handleRequest(debate_event::DebateEvent& event){
    if (!event.user().is_logged_in()) {
        // The virtual renderer signs every sessionless request in as a
        // visitor before it gets here, so this is not reached from a browser.
        // There is no login page any more: answer with the home shelf.
        Log::warn("[DebateModerator] Request without a signed-in user; answering with the home page.");
        moderator_to_vr::ModeratorToVRMessage res;
        res.mutable_user()->mutable_engagement()->set_current_action(user_engagement::ACTION_HOME);
        HomePageResponseGenerator::BuildHomePageResponse(res, 0, debateWrapper);
        return res;
    }
    apply(event);
    // Only a request of its own is activity: the steps an import or a
    // walkthrough replays through apply() are not.
    activityLog.recordEvent(event, event.user().user_id());
    dropStaleAccept(event.user().user_id());
    return buildResponseMessage(event.user().user_id());
}

void DebateModerator::apply(debate_event::DebateEvent& event) {
    // Process the debate event and update the database accordingly
    const int user_id = event.user().user_id();
    if (!event.user().is_logged_in()) {
        return;
    }
    Log::info("[DebateModerator] Handling request for user: " + std::to_string(user_id));

    if (demo_mode::kReadOnlyMode && isViewerBlockedEvent(event.type())) {
        Log::info("[DebateModerator] Viewer mode blocked event type: " + std::to_string(event.type()));
        event.set_type(debate_event::NONE);
    }

    // Read from the user record, not the event: user_id is what acts.
    const std::string actingName = dbWrapper.users.getUsername(user_id);
    const bool anonymous = anonymous_user::IsAnonymousUsername(actingName);

    // For whoever the AI is off (DEBATE_AI=off, or =admins and not an admin)
    // the AI events are ignored: the pages don't offer them, and a stale or
    // hand-made request should get no ten-second wait for an error.
    if (!ai_availability::EnabledFor(actingName) &&
        (event.type() == debate_event::ASK_CHAT || event.type() == debate_event::GENERATE_BRIEF ||
         event.type() == debate_event::GENERATE_DEBATE)) {
        Log::info("[DebateModerator] AI is off for this user; ignoring event type: " + std::to_string(event.type()));
        event.set_type(debate_event::NONE);
    }
    // Importing is for the names in DEBATE_ADMINS; anyone else's press (a
    // stale page, a hand-made request) does nothing.
    if (isAdminEvent(event.type()) && (anonymous || !admins::IsAdmin(actingName))) {
        Log::warn("[DebateModerator] Admin-only event type " + std::to_string(event.type()) +
                  " ignored from user " + std::to_string(user_id));
        event.set_type(debate_event::NONE);
    }
    // Accept needs the invite to a match nobody has joined yet. Anything else
    // (a stale page, a hand-made request) asks for no sign-in: the page that
    // comes back shows how the match stands.
    if (anonymous && event.type() == debate_event::DUEL_JOIN) {
        const int matchId = event.duel_action().debate_id();
        const user_engagement::UserEngagement at = debateWrapper.getUserProtobuf(user_id).engagement();
        if (!DuelHandler::CanAccept(matchId, event.duel_action().invite_code(), debateWrapper)) {
            event.set_type(debate_event::NONE);
        } else if (at.current_action() != user_engagement::ACTION_DEBATING ||
                   at.debating_info().debate_id() != matchId) {
            // Pressed in a tab left open while they read something else.
            MoveUserHandler::EnterDebate(matchId, user_id, debateWrapper);
        }
    }
    // A visitor who goes on to anything else has left the sign-in they were
    // asked for; it must not greet them on the next page.
    if (anonymous && event.type() != debate_event::NONE && event.type() != debate_event::LOGIN &&
        event.type() != debate_event::EVENT_KIND_UNSPECIFIED && !isAnonymousBlockedEvent(event.type())) {
        forgetSignIn(user_id);
    }
    if (isAnonymousBlockedEvent(event.type()) && anonymous) {
        Log::info("[DebateModerator] Anonymous visitor blocked event type: " + std::to_string(event.type()));
        // Still never acted on as the visitor. A press that starts something
        // (Challenge, Agree, Support, create...) is remembered on the
        // visitor's record and the sign-in modal opens; after a successful
        // sign-in the press is replayed as the signed-in user (see
        // takePendingSignIn).
        if (anonymous_user::OpensSignIn(event.type())) {
            debate_event::DebateEvent remembered = event;
            remembered.clear_user();
            user::User visitor = debateWrapper.getUserProtobuf(user_id);
            visitor.set_sign_in_open(true);
            visitor.set_pending_action(remembered.SerializeAsString());
            debateWrapper.updateUserProtobuf(user_id, visitor);
            Log::info("[DebateModerator] Sign-in requested; remembered event type " +
                      std::to_string(event.type()) + " for visitor " + std::to_string(user_id));
        }
        event.set_type(debate_event::NONE);
    }
    // The header's "Sign in" is a visitor's only: a signed-in user's record
    // never carries the modal (it would greet them again at their next visit).
    if (event.type() == debate_event::OPEN_SIGN_IN && !anonymous) {
        event.set_type(debate_event::NONE);
    }

    if (demo_mode::disableClaimHistoryGuideAndReport && isClaimMetaSectionBlockedEvent(event.type())) {
        Log::info("[DebateModerator] Claim meta UI blocked event type: " + std::to_string(event.type()));
        event.set_type(debate_event::NONE);
    }

    // 1v1 matches (utils/Duel.h). Their own presses go to DuelHandler, and so
    // does every ordinary change that would land in one, before anything below
    // can act on it. The lock is held to the end of this event.
    std::unique_lock<std::recursive_mutex> duelLock;
    if (DuelHandler::IsDuelEvent(event.type())) {
        duelLock = DuelHandler::Lock();
        DuelHandler::Handle(event, user_id, static_cast<int64_t>(std::time(nullptr)), debateWrapper, dbWrapper,
                            [&](debate_event::DebateEvent& step) { runLogged(user_id, step); });
        std::lock_guard<std::mutex> cards(homeCardCacheMutex);
        homeCardCache.clear();
        return;
    }
    if (event.type() == debate_event::DELETE_DEBATE || event.type() == debate_event::CLEAR_DEBATES) {
        duelLock = DuelHandler::Lock();  // not while somebody is taking the seat
    } else if (isClosedInDuel(event.type())) {
        // A match is played with the ordinary buttons: DuelHandler takes the
        // press as a move of the player's turn, lets it through (a form opening
        // or closing), or refuses it.
        duelLock = DuelHandler::Lock();
        switch (DuelHandler::Ordinary(event, user_id, static_cast<int64_t>(std::time(nullptr)), debateWrapper,
                                      dbWrapper, [&](debate_event::DebateEvent& step) { runLogged(user_id, step); })) {
            case DuelHandler::Outcome::kHandled: {
                std::lock_guard<std::mutex> cards(homeCardCacheMutex);
                homeCardCache.clear();
                return;
            }
            case DuelHandler::Outcome::kRefused:
                event.set_type(debate_event::NONE);
                break;
            default:
                break;
        }
    }

    // A concession made for a voice -- Dream giving up a claim the reader
    // entered in his name -- is the voice's move, not the reader's. Only the
    // reader who typed the conceded claim may make it, and only for the voice
    // that claim names, so no one concedes for an account that speaks for
    // itself. Anything else is refused rather than conceded as the reader.
    int concederId = 0;
    // Conceding a claim you entered in someone else's voice concedes for that
    // voice: the claim is theirs to give up, not yours.
    if (event.type() == debate_event::CONCEDE_CHALLENGE && event.concede_challenge().voice().empty()) {
        const debate::Relationship::Link link =
            debateWrapper.getLinkById(event.concede_challenge().challenge_link_id()).link();
        const debate::Claim target = link.link_type() == debate::LinkType::CHALLENGE
            ? debateWrapper.getClaimById(link.connect_to()) : debate::Claim();
        if (target.voice_id() > 0 && target.voice_id() != user_id && target.creator_id() == user_id) {
            event.mutable_concede_challenge()->set_voice(dbWrapper.users.getUsername(target.voice_id()));
        }
    }
    if (event.type() == debate_event::CONCEDE_CHALLENGE && !event.concede_challenge().voice().empty()) {
        const std::string& raw = event.concede_challenge().voice();
        const size_t first = raw.find_first_not_of(" \t\r\n");
        const size_t last = raw.find_last_not_of(" \t\r\n");
        const int voiceId = first == std::string::npos
            ? -1 : dbWrapper.users.getUserId(raw.substr(first, last - first + 1));
        const debate::Relationship::Link link =
            debateWrapper.getLinkById(event.concede_challenge().challenge_link_id()).link();
        const debate::Claim target = link.link_type() == debate::LinkType::CHALLENGE
            ? debateWrapper.getClaimById(link.connect_to()) : debate::Claim();
        if (voiceId > 0 && target.id() > 0 && target.voice_id() == voiceId && target.creator_id() == user_id) {
            concederId = voiceId;
        } else {
            Log::warn("[DebateModerator] Concession for voice '" + raw + "' refused from user " +
                      std::to_string(user_id) + ": the conceded claim is not one they entered in that voice.");
            event.set_type(debate_event::NONE);
        }
    }

    // The concession's words, if it has any: a box under the challenge,
    // added as an ordinary claim -- logged, and open to challenge, since a
    // concession is often partial -- before the concession that points at it.
    int concessionClaimId = 0;
    if (event.type() == debate_event::CONCEDE_CHALLENGE &&
        event.concede_challenge().statement().claim().find_first_not_of(" \t\r\n") != std::string::npos) {
        const debate::Relationship::Link link =
            debateWrapper.getLinkById(event.concede_challenge().challenge_link_id()).link();
        const int challengeClaimId = link.link_type() == debate::LinkType::CHALLENGE ? link.connect_from() : 0;
        if (challengeClaimId > 0) {
            const std::vector<int> before = debateWrapper.findLinksUnder(challengeClaimId);

            debate_event::DebateEvent select;
            *select.mutable_user() = event.user();
            select.set_type(debate_event::SELECT_CLAIM);
            select.mutable_select_claim()->set_claim_id(challengeClaimId);
            apply(select);

            debate_event::DebateEvent add;
            *add.mutable_user() = event.user();
            add.set_type(debate_event::ADD_CHILD_CLAIM);
            *add.mutable_add_child_claim() = event.concede_challenge().statement();
            add.mutable_add_child_claim()->clear_extra_claims();
            add.mutable_add_child_claim()->clear_extra_descriptions();
            add.mutable_add_child_claim()->set_voice(event.concede_challenge().voice());
            apply(add);

            for (int linkId : debateWrapper.findLinksUnder(challengeClaimId)) {
                if (std::find(before.begin(), before.end(), linkId) != before.end()) continue;
                const debate::Relationship::Link added = debateWrapper.getLinkById(linkId).link();
                if (added.connect_from() == challengeClaimId) concessionClaimId = added.connect_to();
            }
        }
    }

    // Implicit membership: anyone signed in may enter any debate, and their
    // first contribution makes them a member. Members' claims and stances
    // are what a debate's collection is built from, so this comes before
    // the event is handled.
    if (!anonymous && isContributionEvent(event.type())) {
        const user::User actor = debateWrapper.getUserProtobuf(user_id);
        const int debateId = actor.engagement().debating_info().debate_id();
        if (actor.engagement().current_action() == user_engagement::ACTION_DEBATING && debateId > 0) {
            const std::vector<int> members = debateWrapper.findUsersInDebate(debateId);
            if (std::find(members.begin(), members.end(), user_id) == members.end()) {
                debateWrapper.addMemberToDebate(debateId, user_id);
                Log::info("[DebateModerator] User " + std::to_string(user_id) + " joined debate " +
                          std::to_string(debateId) + " implicitly (first contribution, event type " +
                          std::to_string(event.type()) + ").");
            }
        }
    }

    runLogged(user_id, event, concederId, concessionClaimId);
}

void DebateModerator::runLogged(const int& user_id, debate_event::DebateEvent& event, int concederId,
                                int concessionClaimId) {
    // Move log (parallel record -- nothing reads it yet). Split around the
    // dispatch because an event describes intent while the log records outcome:
    // deletions are only readable before, creations only after. All of the
    // event-to-move mapping lives in MoveLogger; nothing here or in any handler
    // knows what a move is.
    MoveLogger::PreState movePre = MoveLogger::capture(event, user_id, debateWrapper);
    movePre.concederId = concederId;
    movePre.concessionClaimId = concessionClaimId;

    handleDebateEvent(user_id, event);
    if (!leavesDebatesUnchanged(event.type())) {
        std::lock_guard<std::mutex> lock(homeCardCacheMutex);
        homeCardCache.clear();
    }

    MoveLogger::logForEvent(event, user_id, movePre, debateWrapper, dbWrapper);
}

void DebateModerator::handleDebateEvent(const int& user_id, debate_event::DebateEvent& event) {
    // for now we are going to convert to user_id here
    // int user_id = userDb.getUserId(user);
    // Determine the type of event and call the appropriate handler
    switch (event.type()) {
        case debate_event::NONE:
            Log::info("[DebateModerator] Event Type: NONE");
            break;
        case debate_event::CREATE_DEBATE: {
            Log::info("[DebateModerator] Event Type: CREATE_DEBATE");
            // The page has done its job either way. Its rules are the ones the
            // creator pressed (HomeView.create_draft), read before it goes.
            debate::DuelSettings rules;
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                rules = view->create_draft().settings();
                view->set_create_open(false);
                view->clear_create_draft();
            });
            debate::Source rootSource;
            rootSource.set_url(event.create_debate().source_url());
            rootSource.set_excerpt(event.create_debate().source_excerpt());
            rootSource.set_image_url(SourceImageLink(event.create_debate().source_image_url()));
            if (event.create_debate().one_on_one()) {
                // The creator defends it in their own name. Into it at once:
                // that is where the invite link is.
                const int id = DebateHandler::AddDebate(event.create_debate().debate_topic(), user_id, debateWrapper,
                                                        0, nullptr, event.create_debate().debate_name());
                if (id > 0) {
                    DuelHandler::MakeDuel(id, user_id, debateWrapper, &rules);
                    MoveUserHandler::EnterDebate(id, user_id, debateWrapper);
                }
                break;
            }
            DebateHandler::AddDebate(event.create_debate().debate_topic(), user_id, debateWrapper,
                                     resolveVoice(event.create_debate().voice()), &rootSource,
                                     event.create_debate().debate_name());
            break;
        }
        case debate_event::CLEAR_DEBATES:
            Log::info("[DebateModerator] Event Type: CLEAR_DEBATES");
            DebateHandler::ClearDebates(user_id, debateWrapper);
            break;
        case debate_event::DELETE_DEBATE:
            Log::info("[DebateModerator] Event Type: DELETE_DEBATE");
            DebateHandler::DeleteDebate(event.delete_debate().debate_id(), user_id, debateWrapper);
            break;
        case debate_event::JOIN_DEBATE:
            Log::info("[DebateModerator] Event Type: JOIN_DEBATE");
            DebateHandler::JoinDebateAsMember(event.join_debate().debate_id(), user_id, debateWrapper);
            break;
        case debate_event::ENTER_DEBATE:
            Log::info("[DebateModerator] Event Type: ENTER_DEBATE");
            MoveUserHandler::EnterDebate(event.enter_debate().debate_id(), user_id, debateWrapper);
            break;
        case debate_event::OPEN_DEBATE_BRIEF:
            // A card on the home shelf, or a /debate/<id> link: into the
            // debate, on its Debate tab (the map), like every other way in;
            // the Brief is one press away (Roger, Dec 25: newcomers missed
            // the map). The name is kept from when it opened the Brief.
            Log::info("[DebateModerator] Event Type: OPEN_DEBATE_BRIEF");
            MoveUserHandler::EnterDebate(event.enter_debate().debate_id(), user_id, debateWrapper);
            break;
        case debate_event::FEEDBACK_OPEN:
        case debate_event::FEEDBACK_CLOSE: {
            // The feedback form, over the page they are on (page unchanged).
            user::User u = debateWrapper.getUserProtobuf(user_id);
            u.set_feedback_open(event.type() == debate_event::FEEDBACK_OPEN);
            u.clear_feedback_notice();
            u.clear_feedback_draft();
            u.clear_feedback_email_draft();
            debateWrapper.updateUserProtobuf(user_id, u);
            break;
        }
        case debate_event::FEEDBACK_SEND: {
            // Stored with where they were, their handle and theme; no IP.
            user::User u = debateWrapper.getUserProtobuf(user_id);
            const std::string name = dbWrapper.users.getUsername(user_id);
            const bool member = !anonymous_user::IsAnonymousUsername(name);
            const std::string why = activityLog.addFeedback(
                user_id, name, member, feedbackPage(u), u.theme().empty() ? "dark" : u.theme(),
                event.send_feedback().width(), event.send_feedback().text(), event.send_feedback().email());
            Log::info("[DebateModerator] Event Type: FEEDBACK_SEND (" + (why.empty() ? std::string("stored") : why) + ")");
            u.set_feedback_open(true);
            u.set_feedback_notice(why.empty() ? "sent" : why);
            u.set_feedback_draft(why.empty() ? "" : event.send_feedback().text().substr(0, 8000));
            u.set_feedback_email_draft(why.empty() ? "" : event.send_feedback().email().substr(0, 400));
            debateWrapper.updateUserProtobuf(user_id, u);
            break;
        }
        case debate_event::FEEDBACK_DONE: {
            // The admin's "Mark done" on the Activity view; the view stays.
            const int id = std::atoi(event.explore_option().value().c_str());
            Log::info("[DebateModerator] Event Type: FEEDBACK_DONE (" + std::to_string(id) + ")");
            activityLog.toggleFeedbackDone(id);
            break;
        }
        case debate_event::SET_THEME: {
            // The reader's colours: kept on their record, page unchanged.
            const std::string& theme = event.set_theme().theme();
            if (themes::IsTheme(theme)) {
                user::User u = debateWrapper.getUserProtobuf(user_id);
                u.set_theme(theme);
                debateWrapper.updateUserProtobuf(user_id, u);
            }
            break;
        }
        case debate_event::GO_HOME:
            Log::info("[DebateModerator] Event Type: GO_HOME");
            updateHomeView(user_id, debateWrapper, closeProfile);
            break;
        case debate_event::GO_TO_HOME_TAB:
            Log::info("[DebateModerator] Event Type: GO_TO_HOME_TAB (" + event.home_tab().tab() + ")");
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                closeProfile(view);
                view->set_home_tab(event.home_tab().tab());
                // A tab leaves the New debate page (what was typed is kept).
                view->set_create_open(false);
            });
            break;
        case debate_event::OPEN_PROFILE: {
            // By id, or by handle from a /user/@<handle> link (-1 if nobody
            // has it: the page says there is no profile there).
            int target = event.open_profile().user_id();
            if (target <= 0 && !event.open_profile().handle().empty()) {
                target = dbWrapper.users.getUserIdIgnoringCase(event.open_profile().handle());
            }
            Log::info("[DebateModerator] Event Type: OPEN_PROFILE (user_id=" + std::to_string(target) + ")");
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                closeProfile(view);
                view->set_create_open(false);
                view->set_profile_user_id(target);
            });
            break;
        }
        case debate_event::SET_DISPLAY_NAME:
        case debate_event::CONNECT_GOOGLE: {
            // Settings. The display name is set here; Connect Google was
            // carried out by the virtual renderer, which sends its result.
            const bool google = event.type() == debate_event::CONNECT_GOOGLE;
            if (anonymous_user::IsAnonymousUsername(dbWrapper.users.getUsername(user_id))) break;
            const std::string value = event.explore_option().value();
            const std::string error = google ? value : accountService.SetDisplayName(user_id, value);
            Log::info(std::string("[DebateModerator] Event Type: ") + (google ? "CONNECT_GOOGLE" : "SET_DISPLAY_NAME") +
                      (error.empty() ? " (done)" : " (refused: " + error + ")"));
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                closeProfile(view);
                view->set_create_open(false);
                view->set_profile_user_id(user_id);
                view->set_profile_tab("settings");
                view->set_profile_panel(google ? (error.empty() ? "connected" : "google") : (error.empty() ? "" : "displayname"));
                view->set_profile_error(error);
                if (!google && !error.empty()) view->set_profile_draft(value);
            });
            break;
        }
        case debate_event::PROFILE_PANEL: {
            // Change username / Delete account, on your own profile only.
            const std::string panel = event.explore_option().value();
            Log::info("[DebateModerator] Event Type: PROFILE_PANEL (" + panel + ")");
            if (anonymous_user::IsAnonymousUsername(dbWrapper.users.getUsername(user_id))) break;
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                if (view->profile_user_id() != user_id) return;
                view->set_profile_panel(panel == "rename" || panel == "delete" || panel == "displayname" ? panel : "");
                view->clear_profile_error();
                view->clear_profile_draft();
            });
            break;
        }
        case debate_event::RENAME_ACCOUNT:
        case debate_event::DELETE_ACCOUNT:
            // Carried out by the virtual renderer before it gets here (it
            // owns the session cookie); reaching this means it was refused.
            Log::info(std::string("[DebateModerator] Event Type: ") +
                      (event.type() == debate_event::RENAME_ACCOUNT ? "RENAME_ACCOUNT" : "DELETE_ACCOUNT") +
                      " not carried out for user " + std::to_string(user_id));
            break;
        case debate_event::IMPORT_OPEN:
            Log::info("[DebateModerator] Event Type: IMPORT_OPEN");
            ImportHandler::Open(user_id, *this);
            break;
        case debate_event::IMPORT_CLOSE:
            Log::info("[DebateModerator] Event Type: IMPORT_CLOSE");
            ImportHandler::Close(user_id, *this);
            break;
        case debate_event::IMPORT_PREVIEW:
            Log::info("[DebateModerator] Event Type: IMPORT_PREVIEW");
            ImportHandler::Preview(event.import_debate().text(), user_id, *this);
            break;
        case debate_event::IMPORT_PUBLISH:
            Log::info("[DebateModerator] Event Type: IMPORT_PUBLISH");
            ImportHandler::Publish(event.import_debate().text(), user_id, *this);
            break;
        case debate_event::ACTIVITY_OPEN:
        case debate_event::ACTIVITY_CLOSE:
        case debate_event::ACTIVITY_FILTER: {
            // The admin's activity log, on their own profile in place of it.
            const std::string filter = event.explore_option().value();
            Log::info("[DebateModerator] Event Type: ACTIVITY (" + std::to_string(event.type()) + ")");
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                closeProfile(view);
                view->set_profile_user_id(user_id);
                if (event.type() == debate_event::ACTIVITY_CLOSE) return;
                view->set_activity_open(true);
                view->set_activity_filter(
                    event.type() == debate_event::ACTIVITY_FILTER && (filter == "members" || filter == "visitors")
                        ? filter : "");
            });
            break;
        }
        case debate_event::OPEN_CREATE_DEBATE:
        case debate_event::CLOSE_CREATE_DEBATE: {
            const bool open = event.type() == debate_event::OPEN_CREATE_DEBATE;
            Log::info(std::string("[DebateModerator] Event Type: ") + (open ? "OPEN_CREATE_DEBATE" : "CLOSE_CREATE_DEBATE"));
            // "Challenge X to a 1v1" on a profile: the page opens on a match,
            // with X noted as the one meant (they still join by the link).
            const std::string choice = event.create_debate().draft_choice();
            int opponent = 0;
            std::string opponentName;
            if (open && site_switches::DuelsOn() && choice.rfind("opponent_", 0) == 0) {
                opponent = std::atoi(choice.substr(std::string("opponent_").size()).c_str());
                const user::User them = opponent > 0 && opponent != user_id ? debateWrapper.getUserProtobuf(opponent)
                                                                            : user::User();
                const bool member = !them.username().empty() &&
                                    (!them.password_hash().empty() || !them.google_sub().empty()) &&
                                    !anonymous_user::IsAnonymousUsername(them.username()) &&
                                    !username_policy::IsDeletedName(them.username());
                if (member) opponentName = them.username();
                else opponent = 0;
            }
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                view->set_create_open(open);
                // Cancel throws the page's draft away; a tab only leaves it.
                if (!open) view->clear_create_draft();
                if (open && opponent == 0) {
                    // "+ New debate" itself names nobody.
                    view->mutable_create_draft()->clear_opponent_id();
                    view->mutable_create_draft()->clear_opponent_name();
                }
                if (opponent > 0) {
                    closeProfile(view);
                    view->mutable_create_draft()->set_match(true);
                    view->mutable_create_draft()->set_opponent_id(opponent);
                    view->mutable_create_draft()->set_opponent_name(opponentName);
                }
            });
            // And what the last generation said, unless one is still running:
            // an old error or note would otherwise hold the page open.
            if (!open && !debateWrapper.getUserProtobuf(user_id).engagement().ai_job().pending()) {
                AiAuthorHandler::DismissNotice(user_id, debateWrapper);
            }
            break;
        }
        case debate_event::CREATE_DRAFT: {
            // A choice on the New debate page, with what the boxes held.
            const std::string choice = event.create_debate().draft_choice();
            Log::info("[DebateModerator] Event Type: CREATE_DRAFT (" + choice + ")");
            const size_t split = choice.find('_');
            const std::string what = choice.substr(0, split);
            const std::string value = split == std::string::npos ? "" : choice.substr(split + 1);
            const long long number = std::atoll(value.c_str());
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                user_engagement::CreateDraft* d = view->mutable_create_draft();
                const debate_event::CreateDebate& typed = event.create_debate();
                if (d->generate()) {
                    d->set_generate_topic(typed.generate_topic());
                } else {
                    d->set_claim(typed.debate_topic());
                    d->set_title(typed.debate_name());
                }
                if (d->quoting() && !d->generate()) {
                    d->set_voice(typed.voice());
                    d->set_source_url(typed.source_url());
                }
                debate::DuelSettings* x = d->mutable_settings();
                bool rule = true;
                if (what == "kind") { d->set_match(value == "match"); rule = false; }
                else if (what == "said") { d->set_quoting(value == "quote"); rule = false; }
                else if (what == "write") { d->set_generate(value == "ai"); rule = false; }
                else if (what == "preset") {
                    rule = false;
                    if (value == "quick" || value == "standard" || value == "relaxed") {
                        *x = duel::Preset(value);
                        d->set_preset(value);
                    } else if (value == "custom") {
                        d->set_preset("custom");
                    }
                }
                else if (what == "time") x->set_turn_seconds(number);
                else if (what == "timeout") x->set_timeout_passes(number != 0);
                else if (what == "answer") x->set_answers_optional(number != 0);
                else if (what == "cap") x->set_challenges_per_turn(static_cast<int>(number));
                else if (what == "limit") x->set_turn_limit(static_cast<int>(number));
                else if (what == "first") x->set_defender_first(number != 0);
                else rule = false;
                // Only the choices offered; anything else puts back the preset.
                if (!duel::SettingsProblem(*x).empty()) *x = duel::Preset(d->preset());
                if (rule) d->set_preset("custom");
            });
            break;
        }
        case debate_event::EXPLORE_SEARCH:
            Log::info("[DebateModerator] Event Type: EXPLORE_SEARCH");
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                closeProfile(view);
                view->set_home_tab("explore");
                view->set_explore_query(event.explore_search().query());
                view->set_explore_people(false);
            });
            break;
        case debate_event::EXPLORE_MODE:
        case debate_event::PEOPLE_SEARCH:
            // Explore's Debates | People switch, and the People search.
            Log::info("[DebateModerator] Event Type: " +
                      std::string(event.type() == debate_event::EXPLORE_MODE ? "EXPLORE_MODE" : "PEOPLE_SEARCH"));
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                closeProfile(view);
                view->set_home_tab("explore");
                view->set_create_open(false);
                if (event.type() == debate_event::EXPLORE_MODE) {
                    view->set_explore_people(event.explore_option().value() == "people");
                } else {
                    view->set_explore_people(true);
                    view->set_people_query(event.explore_search().query());
                }
            });
            break;
        case debate_event::PROFILE_TAB: {
            // A profile's tab. "settings:own" is the header menu's Settings:
            // your own profile, on its Settings tab.
            const std::string tab = event.explore_option().value();
            Log::info("[DebateModerator] Event Type: PROFILE_TAB (" + tab + ")");
            if (anonymous_user::IsAnonymousUsername(dbWrapper.users.getUsername(user_id)) && tab == "settings:own") break;
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                if (tab == "settings:own") {
                    closeProfile(view);
                    view->set_create_open(false);
                    view->set_profile_user_id(user_id);
                    view->set_profile_tab("settings");
                    return;
                }
                if (view->profile_user_id() <= 0) return;
                if (tab == "settings" && view->profile_user_id() != user_id) return;
                view->set_profile_tab(tab == "matches" || tab == "waiting" || tab == "settings" ? tab : "");
                view->clear_profile_panel();
                view->clear_profile_error();
            });
            break;
        }
        case debate_event::EXPLORE_FILTER:
            Log::info("[DebateModerator] Event Type: EXPLORE_FILTER (" + event.explore_option().value() + ")");
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                closeProfile(view);
                view->set_home_tab("explore");
                view->set_explore_filter(event.explore_option().value());
                view->set_explore_people(false);
            });
            break;
        case debate_event::EXPLORE_SORT:
            Log::info("[DebateModerator] Event Type: EXPLORE_SORT (" + event.explore_option().value() + ")");
            updateHomeView(user_id, debateWrapper, [&](user_engagement::HomeView* view) {
                closeProfile(view);
                view->set_home_tab("explore");
                view->set_explore_sort(event.explore_option().value());
                view->set_explore_people(false);
            });
            break;
        case debate_event::OPEN_DEBATE_CLAIM:
            // "Answer" under Your debates: into the debate, on the Debate tab,
            // with the challenge that is waiting on the reader selected.
            Log::info("[DebateModerator] Event Type: OPEN_DEBATE_CLAIM");
            if (MoveUserHandler::EnterDebate(event.open_debate_claim().debate_id(), user_id, debateWrapper)) {
                BriefHandler::OpenClaimInDebate(event.open_debate_claim().claim_id(), user_id, debateWrapper);
            }
            break;
        case debate_event::GO_TO_PARENT:
            Log::info("[DebateModerator] Event Type: GO_TO_PARENT");
            MoveUserHandler::GoToParentClaim(user_id, debateWrapper);
            break;
        case debate_event::GO_TO_CLAIM:
            Log::info("[DebateModerator] Event Type: GO_TO_CLAIM");
            MoveUserHandler::GoToClaim(event.go_to_claim().claim_id(), user_id, debateWrapper);
            break;
        case debate_event::SELECT_CLAIM:
            Log::info("[DebateModerator] Event Type: SELECT_CLAIM");
            MoveUserHandler::SelectClaim(event.select_claim().claim_id(), user_id, debateWrapper);
            break;
        case debate_event::SELECT_LINK:
            Log::info("[DebateModerator] Event Type: SELECT_LINK");
            MoveUserHandler::SelectLink(event.select_link().link_id(), user_id, debateWrapper);
            break;
        case debate_event::ASK_CHAT:
            Log::info("[DebateModerator] Event Type: ASK_CHAT");
            ChatHandler::Ask(event.ask_chat().question(), event.ask_chat().quick_prompt(),
                             user_id, debateWrapper);
            break;
        case debate_event::CLEAR_CHAT:
            Log::info("[DebateModerator] Event Type: CLEAR_CHAT");
            ChatHandler::Clear(user_id, debateWrapper);
            break;
        case debate_event::GO_TO_BRIEF:
            Log::info("[DebateModerator] Event Type: GO_TO_BRIEF");
            BriefHandler::Open(user_id, debateWrapper);
            break;
        case debate_event::GENERATE_BRIEF:
            Log::info("[DebateModerator] Event Type: GENERATE_BRIEF");
            BriefHandler::Generate(user_id, debateWrapper);
            break;
        case debate_event::FOCUS_CLAIM:
            Log::info("[DebateModerator] Event Type: FOCUS_CLAIM");
            BriefHandler::Focus(event.select_claim().claim_id(), user_id, debateWrapper);
            break;
        case debate_event::FOCUS_SHOW_ALL:
            Log::info("[DebateModerator] Event Type: FOCUS_SHOW_ALL");
            BriefHandler::ShowAllUnderFocus(user_id, debateWrapper);
            break;
        case debate_event::OPEN_DEBATE_FOCUS:
            // A /debate/N/claim/M address: into the debate on its Brief, then
            // onto that claim. A claim from another debate leaves the whole
            // debate showing, and the address then says it wasn't found.
            Log::info("[DebateModerator] Event Type: OPEN_DEBATE_FOCUS");
            if (MoveUserHandler::EnterDebate(event.open_debate_claim().debate_id(), user_id, debateWrapper)) {
                BriefHandler::Open(user_id, debateWrapper);
                BriefHandler::Focus(event.open_debate_claim().claim_id(), user_id, debateWrapper);
            }
            break;
        case debate_event::OPEN_CLAIM_IN_DEBATE:
            Log::info("[DebateModerator] Event Type: OPEN_CLAIM_IN_DEBATE");
            BriefHandler::OpenClaimInDebate(event.select_claim().claim_id(), user_id, debateWrapper);
            break;
        case debate_event::GENERATE_DEBATE:
            Log::info("[DebateModerator] Event Type: GENERATE_DEBATE");
            AiAuthorHandler::GenerateDebate(event.generate_debate().topic(),
                                            event.generate_debate().passage(), user_id,
                                            debateWrapper);
            break;
        case debate_event::CANCEL_AI_WORK:
            Log::info("[DebateModerator] Event Type: CANCEL_AI_WORK");
            AiAuthorHandler::CancelWork(user_id, debateWrapper);
            break;
        case debate_event::START_TUTORIAL:
            Log::info("[DebateModerator] Event Type: START_TUTORIAL");
            TutorialHandler::Start(event.start_tutorial().script(), user_id, *this);
            break;
        case debate_event::TUTORIAL_NEXT:
            Log::info("[DebateModerator] Event Type: TUTORIAL_NEXT");
            TutorialHandler::Next(user_id, *this);
            break;
        case debate_event::TUTORIAL_EXIT:
            Log::info("[DebateModerator] Event Type: TUTORIAL_EXIT");
            TutorialHandler::Exit(user_id, debateWrapper);
            break;
        case debate_event::OPEN_SIGN_IN:
        case debate_event::CLOSE_SIGN_IN: {
            // Opening from the header asks for nothing in particular; closing
            // forgets whatever the visitor was signing in to do.
            const bool open = event.type() == debate_event::OPEN_SIGN_IN;
            Log::info(std::string("[DebateModerator] Event Type: ") + (open ? "OPEN_SIGN_IN" : "CLOSE_SIGN_IN"));
            user::User userProto = debateWrapper.getUserProtobuf(user_id);
            userProto.set_sign_in_open(open);
            userProto.clear_pending_action();
            debateWrapper.updateUserProtobuf(user_id, userProto);
            break;
        }
        case debate_event::DISMISS_AI_NOTICE:
            Log::info("[DebateModerator] Event Type: DISMISS_AI_NOTICE");
            AiAuthorHandler::DismissNotice(user_id, debateWrapper);
            break;
        case debate_event::OPEN_ADD_CHILD_CLAIM:
            Log::info("[DebateModerator] Event Type: OPEN_ADD_CHILD_CLAIM");
            AddClaimHandler::OpenAddChildClaim(user_id, debateWrapper);
            break;
        case debate_event::CLOSE_ADD_CHILD_CLAIM:
            Log::info("[DebateModerator] Event Type: CLOSE_ADD_CHILD_CLAIM");
            AddClaimHandler::CloseAddChildClaim(user_id, debateWrapper);
            break;
        case debate_event::ADD_CHILD_CLAIM:
            Log::info("[DebateModerator] Event Type: ADD_CHILD_CLAIM");
        {
            std::vector<std::string> claimTexts;
            std::vector<std::string> claimDescriptions;
            claimTexts.push_back(event.add_child_claim().claim());
            claimDescriptions.push_back(event.add_child_claim().description());
            for (const auto& extra : event.add_child_claim().extra_claims()) {
                claimTexts.push_back(extra);
            }
            // Padded so the two stay index-aligned even if the client sent
            // fewer descriptions than claims.
            for (const auto& d : event.add_child_claim().extra_descriptions()) {
                claimDescriptions.push_back(d);
            }
            claimDescriptions.resize(claimTexts.size());
            debate::Source source;
            source.set_url(event.add_child_claim().source_url());
            source.set_excerpt(event.add_child_claim().source_excerpt());
            source.set_image_url(SourceImageLink(event.add_child_claim().source_image_url()));
            AddClaimHandler::AddClaimUnderClaim(
                claimTexts,
                claimDescriptions,
                event.add_child_claim().basis(),
                user_id,
                debateWrapper,
                resolveVoice(event.add_child_claim().voice()),
                &source
            );
        }
            break;
        case debate_event::REPORT_CLAIM:
            Log::info("[DebateModerator] Event Type: REPORT_CLAIM");
            // implement later
            break;
        case debate_event::DELETE_CURRENT_STATEMENT:
            Log::info("[DebateModerator] Event Type: DELETE_CURRENT_STATEMENT");
            DeleteClaimHandler::DeleteCurrentStatement(user_id, debateWrapper);
            break;
        case debate_event::DELETE_CHILD_CLAIM:
            Log::info("[DebateModerator] Event Type: DELETE_CHILD_CLAIM");
            DeleteClaimHandler::DeleteChildClaim(
                event.delete_child_claim().claim_id(),
                user_id,
                debateWrapper
            );
            break;
        case debate_event::START_EDIT_CLAIM_DESCRIPTION:
            Log::info("[DebateModerator] Event Type: START_EDIT_CLAIM_DESCRIPTION");
            EditClaimHandler::StartEditClaimDescription(user_id, debateWrapper);
            break;
        case debate_event::SUBMIT_EDIT_CLAIM_DESCRIPTION:
            Log::info("[DebateModerator] Event Type: SUBMIT_EDIT_CLAIM_DESCRIPTION");
            EditClaimHandler::SubmitEditClaimDescription(
                user_id,
                event.submit_edit_claim_description().new_description(),
                debateWrapper
            );
            break;
        case debate_event::CANCEL_EDIT_CLAIM_DESCRIPTION:
            Log::info("[DebateModerator] Event Type: CANCEL_EDIT_CLAIM_DESCRIPTION");
            EditClaimHandler::CancelEditClaimDescription(user_id, debateWrapper);
            break;
        case debate_event::START_EDIT_CLAIM:
            Log::info("[DebateModerator] Event Type: START_EDIT_CLAIM");
            EditClaimHandler::StartEditClaim(user_id, debateWrapper);
            break;
        case debate_event::SUBMIT_EDIT_CLAIM:
            Log::info("[DebateModerator] Event Type: SUBMIT_EDIT_CLAIM");
            EditClaimHandler::SubmitEditClaim(
                user_id,
                event.submit_edit_claim().new_claim(),
                debateWrapper
            );
            break;
        case debate_event::CANCEL_EDIT_CLAIM:
            Log::info("[DebateModerator] Event Type: CANCEL_EDIT_CLAIM");
            EditClaimHandler::CancelEditClaim(user_id, debateWrapper);
            break;
        case debate_event::CONNECT_FROM_CLAIM:
            Log::info("[DebateModerator] Event Type: CONNECT_FROM_CLAIM");
            ConnectClaimsHandler::ConnectFromClaim(
                user_id,
                event.connect_from_claim().from_claim_id(),
                debateWrapper
            );
            break;
        case debate_event::CONNECT_TO_CLAIM:
            Log::info("[DebateModerator] Event Type: CONNECT_TO_CLAIM");
            ConnectClaimsHandler::ConnectToClaim(
                user_id,
                event.connect_to_claim().to_claim_id(),
                debateWrapper
            );
            break;
        case debate_event::SUBMIT_CONNECT_CLAIMS:
            Log::info("[DebateModerator] Connection: " + event.submit_connect_claims().connection());
            Log::info("[DebateModerator] Event Type: SUBMIT_CONNECT_CLAIMS");
            ConnectClaimsHandler::ConnectClaims(
                user_id,
                event.submit_connect_claims().connection(),
                debateWrapper
            );
            break; 
        case debate_event::CANCEL_CONNECT_CLAIMS:
            Log::info("[DebateModerator] Event Type: CANCEL_CONNECT_CLAIMS");
            ConnectClaimsHandler::CancelConnectClaims(user_id, debateWrapper);
            break;
        case debate_event::DELETE_LINK:
            Log::info("[DebateModerator] Event Type: DELETE_LINK");
            ConnectClaimsHandler::DeleteLinkById(
                user_id,
                event.delete_link().link_id(),
                debateWrapper
            );
            break;
        // challenges
        case debate_event::START_CHALLENGE_CLAIM:
            Log::info("[DebateModerator] Event Type: START_CHALLENGE_CLAIM");
            ChallengeHandler::StartChallengeClaim(user_id, debateWrapper);
            break;
        case debate_event::ADD_CLAIM_TO_BE_CHALLENGED:
            Log::info("[DebateModerator] Event Type: ADD_CLAIM_TO_BE_CHALLENGED");
            ChallengeHandler::AddClaimToBeChallenged(
                event.add_claim_to_be_challenged().claim_id(),
                user_id,
                debateWrapper
            );
            break;
        case debate_event::ADD_LINK_TO_BE_CHALLENGED:
            Log::info("[DebateModerator] Event Type: ADD_LINK_TO_BE_CHALLENGED");
            ChallengeHandler::AddLinkToBeChallenged(
                event.add_link_to_be_challenged().link_id(),
                user_id,
                debateWrapper
            );
            break;
        case debate_event::SUBMIT_CHALLENGE_CLAIM:
            Log::info("[DebateModerator] Event Type: SUBMIT_CHALLENGE_CLAIM");
        {
            std::vector<std::string> challengeTexts;
            std::vector<std::string> challengeDescriptions;
            challengeTexts.push_back(event.submit_challenge_claim().challenge_sentence());
            challengeDescriptions.push_back(event.submit_challenge_claim().challenge_description());
            for (const auto& extra : event.submit_challenge_claim().extra_sentences()) {
                challengeTexts.push_back(extra);
            }
            for (const auto& d : event.submit_challenge_claim().extra_descriptions()) {
                challengeDescriptions.push_back(d);
            }
            challengeDescriptions.resize(challengeTexts.size());
            debate::Source source;
            source.set_url(event.submit_challenge_claim().source_url());
            source.set_excerpt(event.submit_challenge_claim().source_excerpt());
            source.set_image_url(SourceImageLink(event.submit_challenge_claim().source_image_url()));
            ChallengeHandler::SubmitChallengeClaim(
                challengeTexts,
                challengeDescriptions,
                event.submit_challenge_claim().basis(),
                user_id,
                debateWrapper,
                resolveVoice(event.submit_challenge_claim().voice()),
                &source
            );
        }
            break;
        case debate_event::GO_TO_CHALLENGE:
            Log::info("[DebateModerator] Event Type: GO_TO_CHALLENGE");
            MoveUserHandler::GoToChallenge(
                event.go_to_challenge().challenge_id(),
                user_id,
                debateWrapper
            );
            break;
        case debate_event::DELETE_CHALLENGE:
            Log::info("[DebateModerator] Event Type: DELETE_CHALLENGE");
            ChallengeHandler::DeleteChallenge(
                event.delete_challenge().challenge_id(),
                user_id,
                debateWrapper
            );
            break;
        case debate_event::ENDORSE_CLAIM:
            Log::info("[DebateModerator] Event Type: ENDORSE_CLAIM");
            EndorseHandler::Endorse(user_id, event.endorse_claim().claim_id(), debateWrapper);
            break;
        case debate_event::UNENDORSE_CLAIM:
            Log::info("[DebateModerator] Event Type: UNENDORSE_CLAIM");
            EndorseHandler::Unendorse(user_id, event.unendorse_claim().claim_id(), debateWrapper);
            break;
        case debate_event::DISAGREE_CLAIM:
            Log::info("[DebateModerator] Event Type: DISAGREE_CLAIM");
            EndorseHandler::Disagree(user_id, event.disagree_claim().claim_id(), debateWrapper);
            break;
        case debate_event::OPEN_CONCEDE_CHALLENGE:
            Log::info("[DebateModerator] Event Type: OPEN_CONCEDE_CHALLENGE");
            {
                user::User u = debateWrapper.getUserProtobuf(user_id);
                u.mutable_engagement()->mutable_debating_info()->mutable_current_debate_action()->set_action_type(
                    user_engagement::DebatingInfo_CurrentDebateAction::CONCEDING_CHALLENGE);
                debateWrapper.updateUserProtobuf(user_id, u);
            }
            break;
        case debate_event::CONCEDE_CHALLENGE:
            Log::info("[DebateModerator] Event Type: CONCEDE_CHALLENGE");
            {
                int challengeLinkId = event.concede_challenge().challenge_link_id();
                ChallengeHandler::ConcedeChallenge(user_id, challengeLinkId, debateWrapper);
                // The concede form, if it was open, has done its job.
                AddClaimHandler::CloseAddChildClaim(user_id, debateWrapper);
            }
            break;
        case debate_event::CANCEL_CHALLENGE_CLAIM:
            Log::info("[DebateModerator] Event Type: CANCEL_CHALLENGE_CLAIM");
            ChallengeHandler::CancelChallengeClaim(user_id, debateWrapper);
            break;
        case debate_event::OPEN_ADD_CHALLENGE:
            Log::info("[DebateModerator] Event Type: OPEN_ADD_CHALLENGE");
            ChallengeHandler::OpenAddChallenge(user_id, debateWrapper);
            break;
        case debate_event::REMOVE_CLAIM_TO_BE_CHALLENGED:
            Log::info("[DebateModerator] Event Type: REMOVE_CLAIM_TO_BE_CHALLENGED");
            ChallengeHandler::RemoveClaimToBeChallenged(
                event.remove_claim_to_be_challenged().claim_id(),
                user_id,
                debateWrapper
            );
            break;
        case debate_event::REMOVE_LINK_TO_BE_CHALLENGED:
            Log::info("[DebateModerator] Event Type: REMOVE_LINK_TO_BE_CHALLENGED");
            ChallengeHandler::RemoveLinkToBeChallenged(
                event.remove_link_to_be_challenged().link_id(),
                user_id,
                debateWrapper
            );
            break;
        case debate_event::GO_TO_CHALLENGED_PARENT_CLAIM:
            Log::info("[DebateModerator] Event Type: GO_TO_CHALLENGED_PARENT_CLAIM");
            MoveUserHandler::GoToParentClaimOfDebate(user_id, debateWrapper);
            break;
        case debate_event::GO_TO_OVERVIEW:
            Log::info("[DebateModerator] Event Type: GO_TO_OVERVIEW");
            MoveUserHandler::GoToOverview(user_id, debateWrapper);
            break;
        case debate_event::GO_TO_FULL_DEBATE_VIEW:
            Log::info("[DebateModerator] Event Type: GO_TO_FULL_DEBATE_VIEW");
            MoveUserHandler::GoToFullDebateView(user_id, debateWrapper);
            break;
        case debate_event::LEAVE_DEBATE:
            Log::info("[DebateModerator] Event Type: LEAVE_DEBATE");
            DebateHandler::LeaveDebate(
                event.leave_debate().debate_id(),
                user_id,
                debateWrapper,
                dbWrapper
            );
            break;
        case debate_event::START_MODIFICATION_OF_CLAIM:
            Log::info("[DebateModerator] Event Type: START_MODIFICATION_OF_CLAIM");
            ModifyClaimHandler::StartModifyClaim(debateWrapper, user_id);
            break;
        case debate_event::SUBMIT_MODIFICATION_OF_CLAIM:
            Log::info("[DebateModerator] Event Type: SUBMIT_MODIFICATION_OF_CLAIM");
            ModifyClaimHandler::SubmitModifyClaim(debateWrapper, user_id);
            break;
        case debate_event::CANCEL_MODIFICATION_OF_CLAIM:
            Log::info("[DebateModerator] Event Type: CANCEL_MODIFICATION_OF_CLAIM");
            ModifyClaimHandler::CancelModifyClaim(debateWrapper, user_id);
            break;
        default:
            Log::info("[DebateModerator] Event Type: UNKNOWN");
            break;
    }
}

moderator_to_vr::ModeratorToVRMessage DebateModerator::buildResponseMessage(const int& user_id) {
    moderator_to_vr::ModeratorToVRMessage responseMessage;
    // Build the response message based on the current state
    // For example, populate user engagement and debate information
    // so i have to first access the database to get the information about the user engagement
    user::User userProto;

    // std::string user = dbWrapper.users.getUsername(user_id);

    // Fold in any background chat answer BEFORE the user proto is read, so this
    // response carries the current elapsed time or the answer. This is what
    // makes a detached worker visible to the page: the client re-requests
    // while a run is pending, and each request advances what it sees.
    ChatHandler::Refresh(user_id, debateWrapper);
    // The Brief tab's words: a run in flight, or the stored ones for this
    // debate, onto the record the same way.
    BriefHandler::Refresh(user_id, debateWrapper);
    // Generation finishes on a worker; this is where its output becomes
    // claims. It needs the moderator, not just the wrapper, because building
    // goes back through event dispatch.
    AiAuthorHandler::RefreshAiWork(user_id, *this);

    userProto = debateWrapper.getUserProtobuf(user_id);

    // Copy the engagement data
    *responseMessage.mutable_user() = userProto;
    // Older records never stored their own id; the page needs it (whose
    // debates may be deleted).
    responseMessage.mutable_user()->set_user_id(user_id);

    // Strip the credential before it can travel any further. Today this message
    // stays server-side -- MiddleendRequestHandler serialises only the ui::Page
    // to the client, and the frontend decodes nothing but PageSchema -- so this
    // is defence in depth, not a fix for a live leak. It exists so that if this
    // message is ever sent to a client, or logged, or dumped by a debug
    // endpoint, the password hash is already gone. Nothing downstream reads it:
    // verification loads the hash from the database directly
    // (virtualRenderer.cc), never from a response message.
    responseMessage.mutable_user()->clear_password_hash();

    // switch statement for different engagement states
    switch (userProto.engagement().current_action()) {
        case user_engagement::ACTION_HOME:
            Log::info("[DebateModerator] Building HOME page response for user: " + std::to_string(user_id));
            {
                std::lock_guard<std::mutex> lock(homeCardCacheMutex);
                HomePageResponseGenerator::BuildHomePageResponse(responseMessage, user_id, debateWrapper,
                                                                 &homeCardCache);
            }
            // The activity log, for an admin on their own profile only.
            {
                const user_engagement::HomeView& view = userProto.engagement().home_view();
                if (view.activity_open() && view.profile_user_id() == user_id &&
                    admins::IsAdmin(dbWrapper.users.getUsername(user_id))) {
                    *responseMessage.mutable_activity() =
                        activityLog.report(ActivityLog::NowMs(), view.activity_filter());
                }
            }
            break;
            
        case user_engagement::ACTION_DEBATING:
            Log::info("[DebateModerator] Building DEBATE page response for user: " + std::to_string(user_id));
            DebatePageResponseGenerator::BuildDebatePageResponse(responseMessage, user_id, userProto, debateWrapper);
            {
                auto lock = DuelHandler::Lock();
                moderator_to_vr::DuelPage duelPage;
                if (DuelHandler::FillPage(userProto.engagement().debating_info().debate_id(), user_id,
                                          static_cast<int64_t>(std::time(nullptr)), &duelPage, debateWrapper,
                                          dbWrapper)) {
                    *responseMessage.mutable_duel() = duelPage;
                }
            }
            break;
        default:
            // unknown action
            Log::info("[DebateModerator] Unknown user engagement action: " + std::to_string(userProto.engagement().current_action()));
            break;
    }

    return responseMessage;
}

// int DebateModerator::validateAuth(debate_event::DebateEvent& event) {
//     int user_id = dbWrapper.users.getUserId(event.user().username());
//     if (!event.user().is_logged_in()) {
//         Log::debug("[DebateModerator] User not authenticated. Check if they are logging in.");
//         if (event.type() == debate_event::LOGIN) {
//             Log::debug("[DebateModerator] Handling LOGIN event.");
//             // check if the user_id is in the database
//             std::string username = event.login().username(); // this means username is unique for now
//             if (user_id != -1) {
//                 Log::debug("[DebateModerator] User " + username + " logged in successfully with user_id: " + std::to_string(user_id));
//                 event.mutable_user()->set_user_id(user_id);
//                 event.mutable_user()->set_is_logged_in(true);
//             } else {
//                 createUserIfNotExist(username);
//                 user_id = dbWrapper.users.getUserId(username);
//             }
//         }
//         else{
//             return -1; // not logged in and not trying to log in
//         }
//     }
//     else {
//         // check if that user_id exists in the database
//         int check_user_id = event.user().user_id();
//         std::string username = event.user().username();
//         if (!dbWrapper.users.userExists(check_user_id)) {
//             Log::debug("[DebateModerator] User ID " + std::to_string(check_user_id) + " not found in database. Redirecting to login page.");
//             createUserIfNotExist(username);
//             user_id = dbWrapper.users.getUserId(username);
//         }
//     }
//     return user_id;
// }

int DebateModerator::resolveVoice(const std::string& name) {
    const size_t first = name.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return 0;
    }
    const size_t last = name.find_last_not_of(" \t\r\n");
    return createUserIfNotExist(name.substr(first, last - first + 1));
}

int DebateModerator::createUserIfNotExist(const std::string& username) {
    int user_id = dbWrapper.users.getUserId(username);
    if (user_id == -1) {
        user::User newUser;
        newUser.set_username(username);
        newUser.mutable_engagement()->set_current_action(user_engagement::ACTION_HOME);
        // Visitors, voices and new sign-ins all start here.
        newUser.set_joined_at(static_cast<int64_t>(std::time(nullptr)));
        // serialize
        std::vector<uint8_t> serializedNewUser(newUser.ByteSizeLong());
        newUser.SerializeToArray(serializedNewUser.data(), serializedNewUser.size());
        user_id = dbWrapper.users.createUser(username, serializedNewUser);
        if (user_id == -1) {
            // Two requests made the same account at once (a visitor's open
            // tabs, after the sweep removed the name their browser still
            // sends): the other one's insert won. Use that account.
            user_id = dbWrapper.users.getUserId(username);
            Log::warn("[DebateModerator] Creating '" + username + "' raced another request; using user_id " +
                      std::to_string(user_id));
            return user_id;
        }
        newUser.set_user_id(user_id);
        serializedNewUser.resize(newUser.ByteSizeLong());
        newUser.SerializeToArray(serializedNewUser.data(), serializedNewUser.size());
        dbWrapper.users.updateUserProtobuf(user_id, serializedNewUser);
        Log::info("[DebateModerator] Created new user: " + username + " with user_id: " + std::to_string(user_id));
    }
    return user_id;
}
std::string DebateModerator::renameAccount(int userId, const std::string& newName) {
    const size_t first = newName.find_first_not_of(" \t\r\n");
    const size_t last = newName.find_last_not_of(" \t\r\n");
    const std::string wanted = first == std::string::npos ? std::string() : newName.substr(first, last - first + 1);
    const std::string oldName = dbWrapper.users.getUsername(userId);
    const std::string error = accountService.Rename(userId, wanted);
    if (error.empty()) {
        // Every card names people; a cached one would keep the old name.
        std::lock_guard<std::mutex> lock(homeCardCacheMutex);
        homeCardCache.clear();
        if (wanted != oldName) activityLog.record("rename", userId, wanted, 0, 0, oldName);
    }
    MoveUserHandler::GoHome(userId, debateWrapper);
    user::User userProto = debateWrapper.getUserProtobuf(userId);
    user_engagement::HomeView* view = userProto.mutable_engagement()->mutable_home_view();
    view->set_profile_user_id(userId);
    view->set_profile_panel(error.empty() ? "" : "rename");
    view->set_profile_error(error);
    view->set_profile_draft(error.empty() ? std::string() : wanted);
    debateWrapper.updateUserProtobuf(userId, userProto);
    return error;
}

bool DebateModerator::deleteAccount(int userId) {
    const bool closed = accountService.Delete(userId);
    if (closed) {
        {
            std::lock_guard<std::mutex> lock(homeCardCacheMutex);
            homeCardCache.clear();
        }
        // The admin's activity log keeps no name of a closed account (the
        // privacy page says so); its public record keeps the handle.
        const std::string closedName = username_policy::DeletedName(userId);
        activityLog.forgetName(userId, closedName);
        activityLog.record("delete_account", userId, closedName);
    }
    return closed;
}

void DebateModerator::forgetSignIn(int visitorId) {
    user::User visitor = debateWrapper.getUserProtobuf(visitorId);
    if (!anonymous_user::IsAnonymousUsername(visitor.username())) return;
    if (!visitor.sign_in_open() && visitor.pending_action().empty()) return;
    visitor.set_sign_in_open(false);
    visitor.clear_pending_action();
    debateWrapper.updateUserProtobuf(visitorId, visitor);
    Log::info("[DebateModerator] Visitor " + std::to_string(visitorId) + " left a sign-in unfinished; forgotten.");
}

// "Sign in to accept the match" belongs to that match's own page, for as long
// as its seat is free.
void DebateModerator::dropStaleAccept(int visitorId) {
    const user::User visitor = debateWrapper.getUserProtobuf(visitorId);
    if (visitor.pending_action().empty() || !anonymous_user::IsAnonymousUsername(visitor.username())) return;
    debate_event::DebateEvent pending;
    if (!pending.ParseFromString(visitor.pending_action()) || pending.type() != debate_event::DUEL_JOIN) return;
    const debate_event::DuelAction& accept = pending.duel_action();
    const bool onItsPage = visitor.engagement().current_action() == user_engagement::ACTION_DEBATING &&
                           visitor.engagement().debating_info().debate_id() == accept.debate_id();
    if (!onItsPage || !DuelHandler::CanAccept(accept.debate_id(), accept.invite_code(), debateWrapper)) {
        forgetSignIn(visitorId);
    }
}

// A visitor has just signed in -- as a real account, or as "guest" -- and the
// session now belongs to `userId`. Carries the visitor's place over (which
// page, debate, claim, tab) so the user lands where they were, and takes the
// press they were signing in to make OFF the visitor's record before anything
// runs, so it can only ever run once and never as the visitor. Returns true
// with `pending` filled, as the signed-in user, when there is one to replay.
bool DebateModerator::takePendingSignIn(const int& visitorId, const int& userId,
                                        debate_event::DebateEvent* pending) {
    if (visitorId <= 0 || userId <= 0 || visitorId == userId) {
        return false;
    }
    user::User visitor = debateWrapper.getUserProtobuf(visitorId);
    user::User signedIn = debateWrapper.getUserProtobuf(userId);
    if (!anonymous_user::IsAnonymousUsername(visitor.username()) ||
        anonymous_user::IsAnonymousUsername(signedIn.username())) {
        return false;
    }
    const std::string remembered = visitor.pending_action();

    // The visitor's place, onto the signed-in record. The engagement's AI job
    // and walkthrough stay the user's own; the chat is per person, so the
    // visitor's copy is dropped and the user's own transcript loads instead.
    user_engagement::UserEngagement* engagement = signedIn.mutable_engagement();
    engagement->set_current_action(visitor.engagement().current_action());
    engagement->clear_action_info();
    if (visitor.engagement().has_debating_info()) {
        *engagement->mutable_debating_info() = visitor.engagement().debating_info();
        engagement->mutable_debating_info()->clear_chat();
        engagement->mutable_debating_info()->mutable_brief()->set_pending(false);
    } else if (visitor.engagement().has_home_info()) {
        *engagement->mutable_home_info() = visitor.engagement().home_info();
    }
    *engagement->mutable_home_view() = visitor.engagement().home_view();
    *signedIn.mutable_current_scope() = visitor.current_scope();
    *signedIn.mutable_collection_spec() = visitor.collection_spec();
    signedIn.set_sign_in_open(false);
    signedIn.clear_pending_action();

    // The visitor's record forgets the press and the modal, and goes home:
    // signing out later comes back to a visitor on the home page.
    visitor.set_sign_in_open(false);
    visitor.clear_pending_action();
    visitor.mutable_engagement()->set_current_action(user_engagement::ACTION_HOME);
    visitor.mutable_engagement()->mutable_home_info();
    debateWrapper.updateUserProtobuf(visitorId, visitor);
    debateWrapper.updateUserProtobuf(userId, signedIn);
    Log::info("[DebateModerator] Visitor " + std::to_string(visitorId) + " signed in as user " +
              std::to_string(userId) + " (" + signedIn.username() + "); position carried over.");

    if (remembered.empty() || !pending->ParseFromString(remembered)) {
        return false;
    }
    pending->mutable_user()->set_user_id(userId);
    pending->mutable_user()->set_username(signedIn.username());
    pending->mutable_user()->set_is_logged_in(true);
    Log::info("[DebateModerator] Pending action type " + std::to_string(pending->type()) +
              " taken from visitor " + std::to_string(visitorId) + " for replay as user " +
              std::to_string(userId) + " (" + signedIn.username() + ").");
    return true;
}
