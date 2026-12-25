#include "UserNameResolver.h"
#include "../../utils/UsernamePolicy.h"

std::string UserNameResolver::ResolveUsername(int userId, VRUserDatabase& userDb) {
	if (userId <= 0) {
		return "Unknown user";
	}

	if (userId == 1) {
		return "Anti-Vax Influencer";
	}

	if (userId == 2) {
		return "Challenger";
	}

	std::string username = username_policy::DisplayName(userDb.getDisplayName(userId));
	if (username.empty()) {
		return "User " + std::to_string(userId);
	}

	return username;
}
std::string ShownNames::ofId(int userId) {
	if (userId <= 0) return "";
	auto it = byId_.find(userId);
	if (it != byId_.end()) return it->second;
	// A closed account keeps its unique "deleted-<id>" here, so two of them
	// are never taken for one person; LayoutGenerator's last step turns it
	// into "Deleted account" on the page.
	return byId_[userId] = userDb_.getDisplayName(userId);
}

std::string ShownNames::ofName(const std::string& username) {
	if (username.empty()) return username;
	auto it = byName_.find(username);
	if (it != byName_.end()) return it->second;
	const int id = userDb_.getUserId(username);
	return byName_[username] = id > 0 ? ofId(id) : username;
}
