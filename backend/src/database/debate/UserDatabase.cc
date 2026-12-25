#include "UserDatabase.h"
#include <iostream>

UserDatabase::UserDatabase(Database& db) : db_(db) {
    ensureTable();
}

bool UserDatabase::ensureTable() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS USERS (
            ID INTEGER PRIMARY KEY AUTOINCREMENT,
            USERNAME TEXT NOT NULL UNIQUE,
            USER_DATA BLOB
        );
    )";
    if (!db_.execute(sql)) return false;
    // The display name, added after the table was made: a column of its own
    // so a page can look up many names cheaply (NULL or '' = none set).
    bool hasDisplayName = false;
    if (sqlite3_stmt* info = db_.prepare("PRAGMA table_info(USERS);")) {
        while (sqlite3_step(info) == SQLITE_ROW) {
            const unsigned char* column = sqlite3_column_text(info, 1);
            if (column && std::string(reinterpret_cast<const char*>(column)) == "DISPLAY_NAME") hasDisplayName = true;
        }
        sqlite3_finalize(info);
    }
    return hasDisplayName || db_.execute("ALTER TABLE USERS ADD COLUMN DISPLAY_NAME TEXT;");
}

int UserDatabase::createUser(const std::string& username, std::vector<uint8_t> data) {
    const char* sql = "INSERT INTO USERS (USERNAME, USER_DATA) VALUES (?, ?);";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return -1;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    
    if (!data.empty()) {
        sqlite3_bind_blob(stmt, 2, data.data(), data.size(), SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt, 2);
    }

    int result = sqlite3_step(stmt);
    int userId = -1;
    
    if (result == SQLITE_DONE) {
        userId = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));
    } else {
        std::cerr << "Failed to create user: " << sqlite3_errmsg(db_.handle()) << std::endl;
    }

    sqlite3_finalize(stmt);
    return userId;
}


std::vector<uint8_t> UserDatabase::getUserProtobuf(int user_id) {
    std::vector<uint8_t> protobufData;
    const char* sql = "SELECT USER_DATA FROM USERS WHERE ID = ?;";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return protobufData;
    }

    sqlite3_bind_int(stmt, 1, user_id);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const void* blob = sqlite3_column_blob(stmt, 0);
        int blobSize = sqlite3_column_bytes(stmt, 0);
        
        if (blob && blobSize > 0) {
            const uint8_t* data = static_cast<const uint8_t*>(blob);
            protobufData.assign(data, data + blobSize);
        }
    }

    sqlite3_finalize(stmt);
    return protobufData;
}



std::vector<uint8_t> UserDatabase::getUserProtobufByUsername(const std::string& username) {
    std::vector<uint8_t> protobufData;
    const char* sql = "SELECT USER_DATA FROM USERS WHERE USERNAME = ?;";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return protobufData;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const void* blob = sqlite3_column_blob(stmt, 0);
        int blobSize = sqlite3_column_bytes(stmt, 0);
        
        if (blob && blobSize > 0) {
            const uint8_t* data = static_cast<const uint8_t*>(blob);
            protobufData.assign(data, data + blobSize);
        }
    }

    sqlite3_finalize(stmt);
    return protobufData;
}

bool UserDatabase::updateUserProtobuf(int user_id, const std::vector<uint8_t>& protobufData) {
    const char* sql = "UPDATE USERS SET USER_DATA = ? WHERE ID = ?;";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return false;
    }

    if (!protobufData.empty()) {
        sqlite3_bind_blob(stmt, 1, protobufData.data(), protobufData.size(), SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt, 1);
    }
    sqlite3_bind_int(stmt, 2, user_id);

    int result = sqlite3_step(stmt);
    bool success = (result == SQLITE_DONE && sqlite3_changes(db_.handle()) > 0);

    sqlite3_finalize(stmt);
    return success;
}

bool UserDatabase::updateUsername(int user_id, const std::string& newUsername) {
    const char* sql = "UPDATE USERS SET USERNAME = ? WHERE ID = ?;";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, newUsername.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, user_id);

    int result = sqlite3_step(stmt);
    bool success = (result == SQLITE_DONE && sqlite3_changes(db_.handle()) > 0);

    sqlite3_finalize(stmt);
    return success;
}

bool UserDatabase::updateUserPassword(int user_id, const std::string& newPasswordHash) {
    // Note: Password hash should be stored in protobuf data
    // This is a placeholder implementation
    std::cerr << "updateUserPassword: Password should be managed via protobuf data" << std::endl;
    return false;
}

bool UserDatabase::deleteUser(int user_id) {
    const char* sql = "DELETE FROM USERS WHERE ID = ?;";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return false;
    }

    sqlite3_bind_int(stmt, 1, user_id);

    int result = sqlite3_step(stmt);
    bool success = (result == SQLITE_DONE && sqlite3_changes(db_.handle()) > 0);

    sqlite3_finalize(stmt);
    return success;
}

bool UserDatabase::userExists(int user_id) {
    const char* sql = "SELECT 1 FROM USERS WHERE ID = ?;";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return false;
    }

    sqlite3_bind_int(stmt, 1, user_id);

    bool exists = (sqlite3_step(stmt) == SQLITE_ROW);

    sqlite3_finalize(stmt);
    return exists;
}

std::string UserDatabase::getUsername(int id) {
    std::string username;
    const char* sql = "SELECT USERNAME FROM USERS WHERE ID = ?;";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return username;
    }

    sqlite3_bind_int(stmt, 1, id);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        if (text) {
            username = reinterpret_cast<const char*>(text);
        }
    }

    sqlite3_finalize(stmt);
    return username;
}

std::vector<std::pair<int, std::string>> UserDatabase::listUsers() {
    std::vector<std::pair<int, std::string>> out;
    sqlite3_stmt* stmt = db_.prepare("SELECT ID, USERNAME FROM USERS ORDER BY ID;");
    if (!stmt) {
        return out;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 1);
        out.emplace_back(sqlite3_column_int(stmt, 0), text ? reinterpret_cast<const char*>(text) : "");
    }
    sqlite3_finalize(stmt);
    return out;
}

int UserDatabase::findIdIgnoringCase(const std::string& username, int exceptUserId) {
    int userId = -1;
    sqlite3_stmt* stmt = db_.prepare(
        "SELECT ID FROM USERS WHERE (USERNAME = ?1 COLLATE NOCASE OR DISPLAY_NAME = ?1 COLLATE NOCASE) "
        "AND ID != ?2 ORDER BY ID LIMIT 1;");
    if (!stmt) {
        return userId;
    }
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, exceptUserId);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        userId = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return userId;
}

int UserDatabase::getUserId(const std::string& username) {
    int userId = -1;
    const char* sql = "SELECT ID FROM USERS WHERE USERNAME = ?;";
    
    sqlite3_stmt* stmt = db_.prepare(sql);
    if (!stmt) {
        return userId;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        userId = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return userId;
}
std::string UserDatabase::getDisplayName(int id) {
    std::string shown;
    sqlite3_stmt* stmt = db_.prepare(
        "SELECT CASE WHEN DISPLAY_NAME IS NULL OR DISPLAY_NAME = '' THEN USERNAME ELSE DISPLAY_NAME END "
        "FROM USERS WHERE ID = ?;");
    if (!stmt) return shown;
    sqlite3_bind_int(stmt, 1, id);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        if (text) shown = reinterpret_cast<const char*>(text);
    }
    sqlite3_finalize(stmt);
    return shown;
}

std::string UserDatabase::getOwnDisplayName(int id) {
    std::string own;
    sqlite3_stmt* stmt = db_.prepare("SELECT DISPLAY_NAME FROM USERS WHERE ID = ?;");
    if (!stmt) return own;
    sqlite3_bind_int(stmt, 1, id);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        if (text) own = reinterpret_cast<const char*>(text);
    }
    sqlite3_finalize(stmt);
    return own;
}

bool UserDatabase::setDisplayName(int id, const std::string& name) {
    sqlite3_stmt* stmt = db_.prepare("UPDATE USERS SET DISPLAY_NAME = ? WHERE ID = ?;");
    if (!stmt) return false;
    if (name.empty()) sqlite3_bind_null(stmt, 1);
    else sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, id);
    const bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

int UserDatabase::getUserIdIgnoringCase(const std::string& name) {
    int id = -1;
    sqlite3_stmt* stmt = db_.prepare("SELECT ID FROM USERS WHERE lower(USERNAME) = lower(?) ORDER BY ID LIMIT 1;");
    if (!stmt) return id;
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) == SQLITE_ROW) id = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return id;
}
