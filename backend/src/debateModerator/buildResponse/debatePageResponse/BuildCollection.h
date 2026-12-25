#pragma once

#include "collection.pb.h"
#include "debate.pb.h"
#include "../../../utils/DebateWrapper.h"
#include <set>
#include <vector>

// What one reader may not see of a debate, and what they see that is not
// logged yet. Only 1v1 matches have either (utils/Duel.h): the other player's
// turn being written is left out, and the writer sees their own concessions
// before they are made.
struct CollectionFilter {
	std::set<int> hiddenClaims;
	// Filled in by BuildForDebateAndUsers: every relation that touches a
	// hidden claim, which goes with it.
	std::set<int> hiddenRelations;
	std::vector<debate::Move> extraMoves;
	// When set (a 1v1 match), each claim's statuses as the match reads them
	// (username -> status), in place of the ones worked out from the log.
	bool replaceStatuses = false;
	std::map<int, std::map<std::string, debate::ClaimStatus>> statuses;

	// Whether `move` stays: nothing it made or aims at is hidden.
	bool Keeps(const debate::Move& move) const;
};

class BuildCollection {
public:
	static debate::Collection BuildForDebateAndUsers(
		const int& debate_id,
		const std::vector<int>& users_involved_ids,
		DebateWrapper& debateWrapper,
		CollectionFilter* filter = nullptr);

	// The debate's moves as the filter leaves them, with its extra moves at
	// the end (no filter: just the log).
	static std::vector<debate::Move> MovesFor(int debate_id, DebateWrapper& debateWrapper,
	                                          const CollectionFilter* filter);
};
