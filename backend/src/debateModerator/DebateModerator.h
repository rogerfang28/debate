#pragma once

#include <map>
#include <mutex>
#include <string>
#include "moderator_to_vr.pb.h"
#include "debate_event.pb.h"

// database includes
#include "../database/sqlite/Database.h"
#include "../database/debate/DatabaseWrapper.h"

#include "../utils/DebateWrapper.h"
#include "accounts/AccountService.h"
#include "activity/ActivityLog.h"
class DebateModerator {
public:
    // usersDb is the shared users.sqlite3 connection (owned by VirtualRenderer)
    // so the moderator and the renderer read/write the same user records.
    explicit DebateModerator(Database& usersDb);
    ~DebateModerator();

    moderator_to_vr::ModeratorToVRMessage handleRequest(debate_event::DebateEvent& event);
    // handleRequest without building the page to answer with: the event is
    // checked, carried out and logged exactly the same way. For replaying
    // many events inside one request (scenario::Importer), where only the
    // last page is ever shown and building one per step made a 60-claim
    // import take half a minute.
    void apply(debate_event::DebateEvent& event);
    int getUserId(const std::string& username) {
         return dbWrapper.users.getUserId(username);
     }
     DebateWrapper& getDebateWrapper() { return debateWrapper; }
     int createUserIfNotExist(const std::string& username);
     // A voice named on an event, resolved to a user id: blank means "the
     // submitter" (0); a name that is nobody yet becomes a user. That user
     // never logs in; it exists so a claim can be held by "the reporter".
     int resolveVoice(const std::string& name);
     // An anonymous visitor (visitorId) has just signed in as userId: moves
     // the visitor's place onto userId and takes the press they were signing
     // in to make off the visitor's record. True with `pending` filled (as
     // userId) when there is a press to replay through handleRequest.
     bool takePendingSignIn(const int& visitorId, const int& userId,
                            debate_event::DebateEvent* pending);
     // Closes the sign-in modal a visitor left open, and forgets the press it
     // was for. For a page opened or reloaded; nothing for a real account.
     void forgetSignIn(int visitorId);

     // Accounts: names, Google linking, the startup migration, the sweep.
     AccountService& accounts() { return accountService; }
     // The admins' activity log (visits, sign-ins, opens; see ActivityLog.h).
     ActivityLog& activity() { return activityLog; }
     // RENAME_ACCOUNT, carried out for the virtual renderer (which then
     // re-issues the session under the new name): renames `userId` if the
     // rules allow, and leaves their own profile open with the rename form
     // closed -- or still open with the reason in it. "" on success.
     std::string renameAccount(int userId, const std::string& newName);
     // DELETE_ACCOUNT, likewise: closes the account (AccountService::Delete).
     bool deleteAccount(int userId);

private:
    void dropStaleAccept(int visitorId);
    void handleDebateEvent(const int& user_id, debate_event::DebateEvent& event);
    // Carries an event out and writes what it did to the move log.
    void runLogged(const int& user_id, debate_event::DebateEvent& event, int concederId = 0,
                   int concessionClaimId = 0);
    moderator_to_vr::ModeratorToVRMessage buildResponseMessage(const int& user_id);
    int validateAuth(debate_event::DebateEvent& event);
    // The home shelf's cards, by debate id (see HomePageResponseGenerator).
    // Cleared by any event that may change a debate. Requests run on their own
    // threads, so every read, write and clear holds homeCardCacheMutex: two home
    // pages built at once used to write the map together and crash the server.
    std::map<int, moderator_to_vr::DebateTopic> homeCardCache;
    std::mutex homeCardCacheMutex;
    // database classes
    Database globalDb;
    DatabaseWrapper dbWrapper;
    DebateWrapper debateWrapper;
    AccountService accountService;
    ActivityLog activityLog;
};
