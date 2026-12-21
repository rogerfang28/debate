#pragma once
// One word for where a part stands, for the simple layout's list of parts (the
// Brief) and its cards (the map). Read off what is already computed, never a
// verdict:
//   Agreed          OneSided.h: the part's claim was conceded, or both camps hold it
//   Not challenged  SubdebateTally.h: nothing in the part was ever challenged
//   Open            otherwise
// No colour or rule of its own: both layouts call this, so they cannot differ.

#include "OneSided.h"
#include "SubdebateTally.h"

#include <map>
#include <string>

namespace part_state {

inline std::string WordFor(int partId, const std::map<int, onesided::Part>& parts,
                           const rendering_info::FullDebateViewInfo& info) {
    auto p = parts.find(partId);
    if (p != parts.end() && (p->second.conceded || p->second.bothCamps)) return "Agreed";
    if (!ScoreFrom(info, partId).touched()) return "Not challenged";
    return "Open";
}

}  // namespace part_state
