#pragma once

#include <string>
#include <vector>
#include <optional>
#include "../sqlite/Database.h"

// ---------------------------------------
// Class: UserDatabase
// ---------------------------------------
// Provides interface for managing users
// using the Database wrapper class.
// ---------------------------------------
class UserDatabase {
public:
    // Constructor takes a reference to the Database instance
    explicit UserDatabase(Database& db);

    bool ensureTable();

    // Create a new user
    int createUser(const std::string& username, std::vector<uint8_t> data); // return user id
    std::vector<uint8_t> getUserProtobuf(int user_id);
    std::vector<uint8_t> getUserProtobufByUsername(const std::string& username);
    bool updateUserProtobuf(int user_id, const std::vector<uint8_t>& protobufData);
    bool updateUsername(int user_id, const std::string& newUsername);
    bool updateUserPassword(int user_id, const std::string& newPasswordHash);    
    bool deleteUser(int user_id);
    bool userExists(int user_id);
    std::string getUsername(int id);
    // The name shown for someone: their display name, or their username
    // when they set none ("" when there is no such account). Raw: a closed
    // account's "deleted-<id>" comes back as it is.
    std::string getDisplayName(int id);
    // Only the display name they set ("" for none).
    std::string getOwnDisplayName(int id);
    bool setDisplayName(int id, const std::string& name);
    // The account whose username is `name`, ignoring case; -1 if none.
    int getUserIdIgnoringCase(const std::string& name);
    int getUserId(const std::string& username);

    // Every account, as (id, username), by id.
    std::vector<std::pair<int, std::string>> listUsers();

    // The id of an account named `username` ignoring ASCII case, other than
    // `exceptUserId`; -1 when there is none. Usernames are unique ignoring
    // case for every name made from now on (utils/UsernamePolicy.h).
    // The account other than `exceptUserId` whose username or display name
    // is `username`, ignoring case: every name shown on the site is one
    // person's. -1 if none.
    int findIdIgnoringCase(const std::string& username, int exceptUserId = 0);

private:
    Database& db_;
};
