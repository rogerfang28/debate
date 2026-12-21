#pragma once
// Which layout the Brief uses for a debate: the simple one (the debate's name
// and top claim, its conclusion, and a list of its parts, with everything else
// folded under "More detail") or the full one, every section open.
//
// A trial, so it is a switch: DEBATE_SIMPLE_BRIEF lists the debates that get
// the simple layout ("99", "99,100"); every other debate keeps the full one.
// A reader can still ask for the full layout with ?layout=full in the address;
// the browser sends that with every message as the "briefLayout" component,
// and the request handler sets FullRequested for the request it is answering.

#include <cstdlib>
#include <sstream>
#include <string>

namespace brief_layout {

// For the request being answered on this thread: the reader asked for the
// full layout. Set by the request handler before the page is built.
inline thread_local bool fullRequested = false;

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

// Whether `debateId` has the simple layout switched on, whatever this request
// asked for (the before/after switch shows on these debates only).
inline bool SwitchedOn(int debateId) {
    if (debateId <= 0) return false;
    const char* value = std::getenv("DEBATE_SIMPLE_BRIEF");
    return value != nullptr && ListedIn(value, debateId);
}

// Whether the Brief for `debateId` uses the simple layout on this request.
inline bool Simple(int debateId) {
    return !fullRequested && SwitchedOn(debateId);
}

}  // namespace brief_layout
