#pragma once

#include <string>

// Accounts that belong to the site, not to a person, and are kept out of
// sight: "guest", the identity the importer enters a sourced debate as
// (DebateImport.h kOutlineActor; ScenarioImporter's "YOU"). Its claims
// still name who really said them (the quoted voices); only the account
// itself is hidden: no People entry, no profile, never shown as taking part
// (Roger, Dec 25: "why is there a @guest account that is taking part").
// The stored handle stays "guest": the importer depends on it.
namespace site_accounts {

inline bool IsHidden(const std::string& username) { return username == "guest"; }

}  // namespace site_accounts
