#pragma once
// Which layout the Brief uses for a debate: the simple one (the debate's name
// and top claim, its conclusion, and a list of its parts, with everything else
// folded under "More detail") or the full one, every section open.
//
// A trial, so it is a switch: DEBATE_SIMPLE_BRIEF lists the debates that get
// the simple layout ("99", "99,100"); every other debate keeps the full one.
// The before/after switch and ?layout=full are gone (Roger, Dec 24): a listed
// debate always has the simple layout.

#include <cstdlib>
#include <sstream>
#include <string>

namespace brief_layout {

// Whether `debateId` is on the list in `value` (a DEBATE_SIMPLE_BRIEF value).
inline bool ListedIn(const std::string& value, int debateId) {
    std::stringstream in(value);
    std::string item;
    while (std::getline(in, item, ',')) {
        const size_t a = item.find_first_not_of(" \t");
        if (a == std::string::npos) continue;
        const size_t b = item.find_last_not_of(" \t");
        if (item.substr(a, b - a + 1) == std::to_string(debateId)) return true;
    }
    return false;
}

// Whether `debateId` has the simple layout switched on.
inline bool SwitchedOn(int debateId) {
    if (debateId <= 0) return false;
    const char* value = std::getenv("DEBATE_SIMPLE_BRIEF");
    return value != nullptr && ListedIn(value, debateId);
}

// Whether the Brief and map for `debateId` use the simple layout.
inline bool Simple(int debateId) { return SwitchedOn(debateId); }

}  // namespace brief_layout
