#pragma once

#include "collection.pb.h"
#include "layout.pb.h"
#include "moderator_to_vr.pb.h"
#include "rendering_info.pb.h"
#include "user.pb.h"

// A 1v1 match is drawn as the ordinary debate page with the match added on
// top: the two players, whose turn it is, the clock, what is owed, the turn's
// moves and End turn, and the match turn by turn. It reports how a match ended
// and never who was right: no status, score or verdict is computed here.
class DuelView {
public:
    // Tells the ordinary page it is a match: which claims are the viewer's
    // unsent moves, and whether they may change anything now.
    static void MarkMatch(const moderator_to_vr::DuelPage& match, const user::User& viewer,
                          rendering_info::FullDebateViewInfo* info);

    // Adds the match to an ordinary debate page (the Debate view or the Brief).
    static void AddMatchLayer(ui::Page* page, const moderator_to_vr::DuelPage& match,
                              const debate::Collection& collection, const user::User& viewer);
};
