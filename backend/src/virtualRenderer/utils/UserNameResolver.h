#pragma once

#include <map>
#include <string>
#include "../../database/virtualrenderer/VRUserDatabase.h"

class UserNameResolver {
public:
	static std::string ResolveUsername(int userId, VRUserDatabase& userDb);
};

// The names a reader sees. Everything that matches or counts people goes by
// username (unique, and what claim statuses are stored under); only words on
// the page go through here, which gives each person's display name, or
// their username when they set none (a closed account's "deleted-<id>" is
// left for the page's last step to word). Looked up once per person per page.
class ShownNames {
public:
	explicit ShownNames(VRUserDatabase& userDb) : userDb_(userDb) {}
	// "" for no such account.
	std::string ofId(int userId);
	// The name shown for the account called `username`; the name itself when
	// no account has it (a label, "You", "" ...).
	std::string ofName(const std::string& username);

private:
	VRUserDatabase& userDb_;
	std::map<int, std::string> byId_;
	std::map<std::string, std::string> byName_;
};
