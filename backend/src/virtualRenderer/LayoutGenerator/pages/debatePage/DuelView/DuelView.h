#pragma once

#include "collection.pb.h"
#include "layout.pb.h"
#include "moderator_to_vr.pb.h"
#include "user.pb.h"

// The page of a 1v1 match: whose turn it is, the challenge to answer, the time
// left, and everything said so far. It reports how a match ended and never who
// was right: no status, score or verdict is computed here.
class DuelView {
public:
    static ui::Page GenerateDuelPage(const moderator_to_vr::DuelPage& match,
                                     const debate::Collection& collection,
                                     const user::User& viewer);
};
