#pragma once
// Switches for what the public site shows, set in the server's environment.
// Each is off unless set, so a server started without them shows the least:
//
//   DEBATE_HIDDEN_IDS     debates left out of Home and Explore ("12,15"). They
//                         are not deleted: their address still opens them, and
//                         their members still find them under their own debates.
//   DEBATE_DUELS=on       offer 1v1 matches ("Make it a 1v1 match"). Off, the
//                         button is gone and the moderator is never asked for one.
//   DEBATE_LAYOUT_SWITCH=on   show the "Compare layouts" before/after bar on the
//                         debates with the simple layout (BriefLayout.h).

#include <cstdlib>
#include <string>

#include "BriefLayout.h"

namespace site_switches {

inline bool On(const char* name) {
    const char* value = std::getenv(name);
    return value != nullptr && std::string(value) == "on";
}

inline bool Hidden(int debateId) {
    const char* value = std::getenv("DEBATE_HIDDEN_IDS");
    return debateId > 0 && value != nullptr && brief_layout::ListedIn(value, debateId);
}

inline bool DuelsOn() { return On("DEBATE_DUELS"); }

inline bool LayoutSwitchOn() { return On("DEBATE_LAYOUT_SWITCH"); }

}  // namespace site_switches
