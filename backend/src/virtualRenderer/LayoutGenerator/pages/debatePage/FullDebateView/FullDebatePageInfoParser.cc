#include "FullDebatePageInfoParser.h"
#include "user_engagement.pb.h"
#include "collection.pb.h"
#include "../../../../../utils/Log.h"
#include "../../../../../utils/ClaimVoice.h"
#include "../../../../../utils/Ordered.h"
#include "../../../../../utils/Branch.h"
#include "../../../../../utils/SubdebateTally.h"
#include <algorithm>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {
rendering_info::ScopeType MapScopeType(debate::ScopeType scopeType) {
	switch (scopeType) {
		case debate::SINGLE_CLAIM:
			return rendering_info::SINGLE_CLAIM;
		case debate::FULL_DEBATE:
			return rendering_info::FULL_DEBATE;
		default:
			return rendering_info::SCOPE_TYPE_UNSPECIFIED;
	}
}

// ClaimStatus is now a single enum (debate::ClaimStatus) shared between
// debate.proto and rendering_info.proto — no translation needed.
// MapClaimStatus is kept as a pass-through for source compatibility.
debate::ClaimStatus MapClaimStatus(debate::ClaimStatus status) {
	return status;
}

// Look up the per-user claim status from the user_statuses map.
// If the viewer has no entry, default to UNDETERMINED.
// If the viewer IS the creator and has no entry, default to TRUE_CLAIM
// (creator believes their own claim).
debate::ClaimStatus MapClaimStatusForUser(
		const debate::Claim& claim,
		int viewer_user_id,
		const std::string& viewer_username) {
	// Check if viewer has a per-user status entry
	const auto& user_statuses = claim.user_statuses();
	auto it = user_statuses.find(viewer_username);
	if (it != user_statuses.end()) {
		return it->second;
	}
	// No per-user entry: whoever the claim belongs to sees TRUE_CLAIM
	if (viewer_user_id == ClaimVoiceId(claim)) {
		return debate::ClaimStatus::TRUE_CLAIM;
	}
	// Otherwise default to UNDETERMINED
	return debate::ClaimStatus::UNDETERMINED;
}

rendering_info::DebateActionType MapDebateAction(
	user_engagement::DebatingInfo_CurrentDebateAction_ActionType actionType
) {
	switch (actionType) {
		case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_VIEWING_CLAIM:
			return rendering_info::VIEWING_CLAIM;
		case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_ADDING_CHILD_CLAIM:
			return rendering_info::ADDING_CHILD_CLAIM;
		case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_CONNECTING_CLAIMS:
			return rendering_info::CONNECTING_CLAIMS;
		case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_CHALLENGING_CLAIM:
			return rendering_info::CHALLENGING_CLAIM;
		case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_EDITING_CLAIM_DESCRIPTION:
			return rendering_info::EDITING_CLAIM_DESCRIPTION;
		case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_EDITING_CLAIM:
			return rendering_info::EDITING_CLAIM;
		case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_REPORTING_CLAIM:
			return rendering_info::REPORTING_CLAIM;
		default:
			return rendering_info::ACTION_TYPE_UNSPECIFIED;
	}
}
}

rendering_info::DebatePageRenderingInfo FullDebatePageInfoParser::ParseFromUser(user::User userProto, const debate::Collection& collectionProto) {
	rendering_info::DebatePageRenderingInfo info;
	Log::info("[DebatePageInfoParser] collection received: claims_by_id=" + std::to_string(collectionProto.claims_by_id_size()) + ", links_by_id=" + std::to_string(collectionProto.links_by_id_size()));

	// Pass viewer info so tree nodes can show per-user status
	const rendering_info::FullDebateViewInfo fullDebateInfo = ParseFullDebateViewInfo(collectionProto, userProto.user_id(), userProto.username());
	Log::debug("[DebatePageInfoParser] ParseFullDebateViewInfo invoked from ParseFromUser; steps_count=" + std::to_string(fullDebateInfo.steps_size()));

	
	// Set viewer metadata for per-user claim status lookup
	info.set_viewer_user_id(userProto.user_id());
	info.set_viewer_username(userProto.username());
	info.set_scope_type(MapScopeType(userProto.current_scope().scopetype()));

	const user_engagement::DebatingInfo& debatingInfo = userProto.engagement().debating_info();

	info.set_debate_id(userProto.collection_spec().debate_id());
	info.set_is_challenge_debate(false);
	info.set_modifying_current_claim(debatingInfo.modifying_current_claim());
	info.set_current_action(MapDebateAction(debatingInfo.current_debate_action().action_type()));

	// Guard: empty collection can happen after debate/claim deletion flows.
	if (collectionProto.claims_by_id_size() == 0) {
		Log::warn("[DebatePageInfoParser] Collection has no claims. Returning empty debate page rendering info.");
		rendering_info::ClaimRenderInfo* currentClaim = info.mutable_current_claim();
		currentClaim->set_id(0);
		currentClaim->set_sentence("No claim available");
		currentClaim->set_creator_id(0);
		currentClaim->set_status(debate::ClaimStatus::UNDETERMINED);
		info.set_current_claim_description("No claim available.");
		return info;
	}

	// Resolve current claim id deterministically to avoid flicker when stored scope is stale.
	int currentClaimId = userProto.current_scope().single_claim().current_claim_id();
	auto hasClaim = [&collectionProto](int claimId) {
		return claimId > 0 && collectionProto.claims_by_id().find(claimId) != collectionProto.claims_by_id().end();
	};

	if (!hasClaim(currentClaimId) && hasClaim(debatingInfo.current_claim().id())) {
		currentClaimId = debatingInfo.current_claim().id();
	}
	if (!hasClaim(currentClaimId) && hasClaim(debatingInfo.root_claim().id())) {
		currentClaimId = debatingInfo.root_claim().id();
	}
	if (!hasClaim(currentClaimId)) {
		int rootClaimId = -1;
		for (const auto& claimEntry : collectionProto.claims_by_id()) {
			const int candidateId = claimEntry.first;
			bool hasIncomingParentChild = false;
			for (const auto& linkEntry : collectionProto.links_by_id()) {
				const debate::Relationship::Link& link = linkEntry.second.link();
				if (link.link_type() == debate::LinkType::PARENT_CHILD && link.connect_to() == candidateId) {
					hasIncomingParentChild = true;
					break;
				}
			}
			if (!hasIncomingParentChild) {
				if (rootClaimId == -1 || candidateId < rootClaimId) {
					rootClaimId = candidateId;
				}
			}
		}
		if (rootClaimId == -1) {
			for (const auto& claimEntry : collectionProto.claims_by_id()) {
				if (rootClaimId == -1 || claimEntry.first < rootClaimId) {
					rootClaimId = claimEntry.first;
				}
			}
		}
		Log::warn("[DebatePageInfoParser] Current claim ID " + std::to_string(userProto.current_scope().single_claim().current_claim_id()) + " not found in collection! Setting current claim to root claim ID " + std::to_string(rootClaimId));
		currentClaimId = rootClaimId;
		userProto.mutable_current_scope()->mutable_single_claim()->set_current_claim_id(rootClaimId);
	}
	if (currentClaimId <= 0 || collectionProto.claims_by_id().find(currentClaimId) == collectionProto.claims_by_id().end()) {
		Log::warn(
			"[DebatePageInfoParser] No valid current claim could be resolved (currentClaimId=" +
			std::to_string(currentClaimId) + "). Returning empty-safe rendering info."
		);
		rendering_info::ClaimRenderInfo* currentClaim = info.mutable_current_claim();
		currentClaim->set_id(0);
		currentClaim->set_sentence("No claim available");
		currentClaim->set_creator_id(0);
		currentClaim->set_status(debate::ClaimStatus::UNDETERMINED);
		info.set_current_claim_description("No claim available.");
		return info;
	}

	debate::Claim currentClaimProto = collectionProto.claims_by_id().at(currentClaimId);

	info.set_current_claim_description(currentClaimProto.description());

	rendering_info::ClaimRenderInfo* currentClaim = info.mutable_current_claim();
	currentClaim->set_id(currentClaimProto.id());
	currentClaim->set_sentence(currentClaimProto.sentence());
	currentClaim->set_creator_id(currentClaimProto.creator_id());
	currentClaim->set_status(MapClaimStatusForUser(currentClaimProto, userProto.user_id(), userProto.username()));
	for (const auto& linkEntry : collectionProto.links_by_id()) {
		if (MakesGroupOf(linkEntry.second, currentClaim->id())) {
			info.set_current_claim_is_group(true);
			break;
		}
	}
	std::unordered_set<int> visibleClaimIds;
	visibleClaimIds.insert(currentClaim->id());

	Log::debug("[DebatePageInfoParser] Looking up current_claim_id=" + std::to_string(currentClaimId) + " in collection.claims_by_id (size=" + std::to_string(collectionProto.claims_by_id_size()) + ")");
	
	// auto currentClaimIt = collectionProto.claims_by_id().find(currentClaimId);
	// if (currentClaimIt == collectionProto.claims_by_id().end()) {
	// 	Log::warn("[DebatePageInfoParser] Current claim ID " + std::to_string(currentClaimId) + " NOT FOUND in collection!");
	// 	Log::info("[DebatePageInfoParser] Finished copying links: output_count=" + std::to_string(info.links_size()));
	// 	return info;
	// }

	// debate::Claim currentClaimProto = currentClaimIt->second;
	Log::info("[DebatePageInfoParser] Current claim ID: " + std::to_string(currentClaimProto.id()));
	// By relation id throughout: links_by_id is a protobuf map, whose order
	// is unspecified, and these lists reach the page in the order built.
	for (const int linkId : ordered::SortedLinkIds(collectionProto)) {
		const debate::Relationship::Link& linkProto = collectionProto.links_by_id().at(linkId).link();
		if (linkProto.connect_from() != currentClaimProto.id()) {
			continue;
		}
		Log::debug("[DebatePageInfoParser] Processing link_id=" + std::to_string(linkId) + " from current claim");
		if (linkProto.link_type() == debate::LinkType::CHALLENGE) {
			info.set_is_challenge_debate(true);
			Log::debug("[DebatePageInfoParser] Current claim is part of a challenge debate because it has an outgoing CHALLENGE link to claim_id=" + std::to_string(linkProto.connect_to()));
		}
		if (linkProto.link_type() == debate::LinkType::PARENT_CHILD) {
			const int childClaimId = linkProto.connect_to();
			Log::debug("[DebatePageInfoParser] Found parent-child link, child_claim_id=" + std::to_string(childClaimId));
			auto childIt = collectionProto.claims_by_id().find(childClaimId);
			if (childIt != collectionProto.claims_by_id().end()) {
				const debate::Claim& childClaim = childIt->second;
				Log::debug("[DebatePageInfoParser] Adding child claim id=" + std::to_string(childClaim.id()) + ", sentence=\"" + childClaim.sentence() + "\", creator_id=" + std::to_string(childClaim.creator_id()) + ", status=" + std::to_string(childClaim.status()));
				rendering_info::ClaimRenderInfo* outChild = info.add_children_claims();
				outChild->set_id(childClaim.id());
				outChild->set_sentence(childClaim.sentence());
				outChild->set_creator_id(childClaim.creator_id());
				outChild->set_status(MapClaimStatusForUser(childClaim, userProto.user_id(), userProto.username()));
				// Populate per-user status rectangles on child claim
				// Always include at least the viewer's status (default UNDETERMINED if unset)
				{
				    auto statusIt = childClaim.user_statuses().find(userProto.username());
				    if (statusIt != childClaim.user_statuses().end()) {
				        rendering_info::UserStatus* us = outChild->add_user_statuses();
				        us->set_username(userProto.username());
				        us->set_status(statusIt->second);
				    } else {
				        debate::ClaimStatus defaultStatus = (userProto.user_id() == ClaimVoiceId(childClaim))
				            ? debate::ClaimStatus::TRUE_CLAIM
				            : debate::ClaimStatus::UNDETERMINED;
				        rendering_info::UserStatus* us = outChild->add_user_statuses();
				        us->set_username(userProto.username());
				        us->set_status(defaultStatus);
				    }
				}
				// Add other users' statuses
				for (const auto* s : ordered::Entries(childClaim.user_statuses())) {
				    if (s->first == userProto.username()) continue;  // already added above
				    rendering_info::UserStatus* us = outChild->add_user_statuses();
				    us->set_username(s->first);
				    us->set_status(s->second);
				}
				visibleClaimIds.insert(childClaim.id());
			} else {
				Log::warn("[DebatePageInfoParser] Child claim " + std::to_string(childClaimId) + " not found in collection");
			}
		}
	}
	Log::debug("[DebatePageInfoParser] children_claims copied=" + std::to_string(info.children_claims_size()));
	for (int i = 0; i < info.children_claims_size(); ++i) {
		const rendering_info::ClaimRenderInfo& child = info.children_claims(i);
		Log::debug("[DebatePageInfoParser] output child[" + std::to_string(i) + "] id=" + std::to_string(child.id()) + ", sentence=\"" + child.sentence() + "\", creator_id=" + std::to_string(child.creator_id()) + ", status=" + std::to_string(child.status()));
	}

	Log::info(
		"[DebatePageInfoParser] Copying collection links into rendering_info.links: links_by_id_count=" +
		std::to_string(collectionProto.links_by_id_size()) +
		", visible_claim_count=" + std::to_string(visibleClaimIds.size())
	);
	int outputLinkIndex = 0;
	for (const int linkId : ordered::SortedLinkIds(collectionProto)) {
		const debate::Relationship::Link& link = collectionProto.links_by_id().at(linkId).link();
		const bool fromVisible = visibleClaimIds.count(link.connect_from()) > 0;
		const bool toVisible = visibleClaimIds.count(link.connect_to()) > 0;
		const bool isParentChild = (link.link_type() == debate::LinkType::PARENT_CHILD);

		if (!fromVisible || !toVisible || isParentChild) {
			continue;
		}

		Log::debug(
			"[DebatePageInfoParser] Source collection link id=" + std::to_string(linkId) +
			", from=" + std::to_string(link.connect_from()) +
			", to=" + std::to_string(link.connect_to()) +
			", creator_id=" + std::to_string(link.creator_id()) +
			", connection=\"" + link.connection() + "\""
		);
		rendering_info::LinkRenderInfo* outLink = info.add_links();
		outLink->set_id(linkId);
		outLink->set_connect_from(link.connect_from());
		outLink->set_connect_to(link.connect_to());
		outLink->set_connection(link.connection());
		outLink->set_creator_id(link.creator_id());
		Log::debug(
			"[DebatePageInfoParser] Output link[" + std::to_string(outputLinkIndex) + "] id=" + std::to_string(outLink->id()) +
			", from=" + std::to_string(outLink->connect_from()) +
			", to=" + std::to_string(outLink->connect_to()) +
			", creator_id=" + std::to_string(outLink->creator_id()) +
			", connection=\"" + outLink->connection() + "\""
		);
		++outputLinkIndex;
	}
	Log::info(
		"[DebatePageInfoParser] Finished copying links: output_count=" + std::to_string(info.links_size())
	);

	// Find challenge links pointing to current claim from collection
	Log::debug("[DebatePageInfoParser] Scanning for CHALLENGE links pointing to current_claim_id=" + std::to_string(currentClaimId) + ", total_links_in_collection=" + std::to_string(collectionProto.links_by_id_size()));
	int challengeLinkCount = 0;
	for (const auto* linkEntry : ordered::Entries(collectionProto.links_by_id())) {
		const auto& entry = *linkEntry;
		challengeLinkCount++;
		const debate::Relationship::Link& link = entry.second.link();
		Log::debug("[DebatePageInfoParser] Checking link #" + std::to_string(challengeLinkCount) + ": id=" + std::to_string(entry.first) + ", link_type=" + std::to_string(link.link_type()) + ", from=" + std::to_string(link.connect_from()) + ", to=" + std::to_string(link.connect_to()));
		
		// Look for challenge links pointing to current claim
		if (link.link_type() == debate::LinkType::CHALLENGE && 
			link.connect_to() == currentClaimId) {
			
			Log::debug("[DebatePageInfoParser] Found CHALLENGE link pointing to current claim! link_id=" + std::to_string(entry.first) + ", from_claim_id=" + std::to_string(link.connect_from()));
			int challengeClaimId = link.connect_from();
			
			// Find the challenge claim in collection
			auto challengeClaimIt = collectionProto.claims_by_id().find(challengeClaimId);
			if (challengeClaimIt != collectionProto.claims_by_id().end()) {
				const debate::Claim& challengeClaim = challengeClaimIt->second;
				
				rendering_info::ChallengeRenderInfo* outChallenge = info.add_current_challenges();
					outChallenge->set_id(challengeClaimId);
					outChallenge->set_sentence(challengeClaim.sentence());
					outChallenge->set_creator_id(challengeClaim.creator_id());
					outChallenge->set_challenge_link_id(entry.first);
					Log::debug("[DebatePageInfoParser] Added CHALLENGE to rendering_info: id=" + std::to_string(challengeClaimId) + ", sentence=\"" + challengeClaim.sentence() + "\", creator_id=" + std::to_string(challengeClaim.creator_id()) + ", challenge_link_id=" + std::to_string(entry.first));
			} else {
				Log::warn("[DebatePageInfoParser] Challenge claim id=" + std::to_string(challengeClaimId) + " NOT FOUND in collection!");
			}
		}
	}
	Log::debug("[DebatePageInfoParser] Finished scanning challenges: looped_" + std::to_string(challengeLinkCount) + "_times, total_challenges_added=" + std::to_string(info.current_challenges_size()));

	if (debatingInfo.has_connecting_info()) {
		const user_engagement::DebatingInfo_ConnectingInfo& srcConnecting = debatingInfo.connecting_info();
		Log::info(
			"[DebatePageInfoParser] connecting_info present: from_claim_id=" + std::to_string(srcConnecting.from_claim_id()) +
			", to_claim_id=" + std::to_string(srcConnecting.to_claim_id()) +
			", connecting=" + std::string(srcConnecting.connecting() ? "true" : "false") +
			", opened_connect_modal=" + std::string(srcConnecting.opened_connect_modal() ? "true" : "false")
		);
		rendering_info::ConnectingRenderInfo* dstConnecting = info.mutable_connecting_info();
		dstConnecting->set_from_claim_id(srcConnecting.from_claim_id());
		dstConnecting->set_to_claim_id(srcConnecting.to_claim_id());
		dstConnecting->set_connecting(srcConnecting.connecting());
		dstConnecting->set_opened_connect_modal(srcConnecting.opened_connect_modal());
		Log::info(
			"[DebatePageInfoParser] connecting_info copied: from_claim_id=" + std::to_string(dstConnecting->from_claim_id()) +
			", to_claim_id=" + std::to_string(dstConnecting->to_claim_id()) +
			", connecting=" + std::string(dstConnecting->connecting() ? "true" : "false") +
			", opened_connect_modal=" + std::string(dstConnecting->opened_connect_modal() ? "true" : "false")
		);
	} else {
		Log::info("[DebatePageInfoParser] connecting_info missing");
	}

	if (debatingInfo.has_challenging_info()) {
		const user_engagement::DebatingInfo_ChallengingInfo& srcChallenging = debatingInfo.challenging_info();
		rendering_info::ChallengingRenderInfo* dstChallenging = info.mutable_challenging_info();
		for (int i = 0; i < srcChallenging.claim_ids_size(); ++i) {
			dstChallenging->add_claim_ids(srcChallenging.claim_ids(i));
		}
		for (int i = 0; i < srcChallenging.link_ids_size(); ++i) {
			dstChallenging->add_link_ids(srcChallenging.link_ids(i));
		}
		dstChallenging->set_opened_challenge_modal(srcChallenging.opened_challenge_modal());
	}

	return info;
}

rendering_info::FullDebateViewInfo FullDebatePageInfoParser::ParseFullDebateViewInfo(const debate::Collection& collectionProto, int viewer_user_id, const std::string& viewer_username, int viewer_current_claim_id) {
	rendering_info::FullDebateViewInfo info;
	info.set_viewer_user_id(viewer_user_id);
	info.set_viewer_username(viewer_username);
	info.set_viewer_current_claim_id(viewer_current_claim_id);
	Log::debug(
		"[ParseFullDebateViewInfo] Start: claims_by_id=" + std::to_string(collectionProto.claims_by_id_size()) +
		", links_by_id=" + std::to_string(collectionProto.links_by_id_size())
	);

	// Chronological order is inferred by link id ascending.
	std::vector<std::pair<int, debate::Relationship::Link>> linksById;
	linksById.reserve(collectionProto.links_by_id_size());
	for (const auto& entry : collectionProto.links_by_id()) {
		linksById.push_back({entry.first, entry.second.link()});
	}
	std::sort(linksById.begin(), linksById.end(), [](const auto& a, const auto& b) {
		return a.first < b.first;
	});

	// Find a root claim deterministically: no incoming PARENT_CHILD, then lowest id fallback.
	int rootClaimId = -1;
	for (const auto& claimEntry : collectionProto.claims_by_id()) {
		const int candidateId = claimEntry.first;
		bool hasIncomingParentChild = false;
		for (const auto& linkEntry : collectionProto.links_by_id()) {
			const debate::Relationship::Link& link = linkEntry.second.link();
			if (link.link_type() == debate::LinkType::PARENT_CHILD && link.connect_to() == candidateId) {
				hasIncomingParentChild = true;
				break;
			}
		}
		if (!hasIncomingParentChild && (rootClaimId == -1 || candidateId < rootClaimId)) {
			rootClaimId = candidateId;
		}
	}
	if (rootClaimId == -1) {
		for (const auto& claimEntry : collectionProto.claims_by_id()) {
			if (rootClaimId == -1 || claimEntry.first < rootClaimId) {
				rootClaimId = claimEntry.first;
			}
		}
	}
	Log::debug("[ParseFullDebateViewInfo] Resolved rootClaimId=" + std::to_string(rootClaimId));

	// Build full debate tree payload for map rendering.
	rendering_info::FullDebateTree* tree = info.mutable_full_debate_tree();
	if (rootClaimId != -1) {
		tree->set_root_claim_id(rootClaimId);
	}

	std::vector<int> claimIds;
	claimIds.reserve(collectionProto.claims_by_id_size());
	for (const auto& claimEntry : collectionProto.claims_by_id()) {
		claimIds.push_back(claimEntry.first);
	}
	std::sort(claimIds.begin(), claimIds.end());

	std::unordered_set<int> claimIdSet(claimIds.begin(), claimIds.end());
	std::unordered_map<int, std::unordered_set<int>> parentIdsByClaim;
	std::unordered_map<int, std::unordered_set<int>> childIdsByClaim;

	// One tree link per FROM-CLAIM, not per relation.
	//
	// A relation with several from-claims is a single entry in the collection,
	// and its legacy `link` sub-message holds only the first row. Reading that
	// alone would silently drop every source but one. So the from-set is
	// iterated, and each edge carries the RELATION id -- which is how the
	// renderer knows to draw them as one junction rather than several.
	//
	// In relation-id order: the tree's links feed the graph's edges, the Text
	// view's paragraphs and "Who owes a reply", all in the order given here.
	for (const int relationId : ordered::SortedLinkIds(collectionProto)) {
		const debate::Relationship& rel = collectionProto.links_by_id().at(relationId);
		const debate::Relationship::Link& link = rel.link();

		// Where this relation lands in a CLAIM tree. A relation aimed at a
		// claim lands on that claim. A challenge aimed at an ARGUMENT -- an
		// undercut -- has no claim target of its own, but its row records the
		// claim the attacked argument was for; it is drawn beside that claim,
		// as a challenge, so the challenger's claim is placed and visible.
		// Drawing it to the pill itself is the graph's job later; dropping it
		// here made every undercut simply vanish from the page.
		int toClaimId = 0;
		int toRelationId = 0;  // the argument attacked, for an undercut
		if (rel.to_case() == debate::Relationship::kToClaimId) {
			toClaimId = rel.to_claim_id();
		} else if (rel.to_case() == debate::Relationship::kToRelationId &&
		           rel.role() == debate::OPPOSES && link.connect_to() > 0) {
			// On the claim whose side the argument is on (branch::TargetClaimOf).
			toClaimId = branch::TargetClaimOf(collectionProto, rel);
			if (toClaimId <= 0) toClaimId = link.connect_to();
			toRelationId = rel.to_relation_id();
		} else {
			continue;
		}

		rendering_info::FullDebateTreeLinkType outType = rendering_info::FULL_DEBATE_TREE_LINK_TYPE_UNSPECIFIED;
		bool isChallenge = false;
		if (rel.role() == debate::SUPPORTS) {
			outType = rendering_info::FULL_DEBATE_TREE_PARENT_CHILD;
		} else if (rel.role() == debate::OPPOSES) {
			outType = rendering_info::FULL_DEBATE_TREE_CHALLENGE;
			isChallenge = true;
		} else {
			continue;  // ROLE_UNSPECIFIED (legacy NORMAL) is dropped, as before
		}

		for (const int fromClaimId : rel.from_claim_ids()) {
			if (claimIdSet.count(fromClaimId) == 0 || claimIdSet.count(toClaimId) == 0) {
				Log::warn(
					"[ParseFullDebateViewInfo] Skipping tree edge in relation " +
					std::to_string(relationId) + " because endpoint claim is missing"
				);
				continue;
			}

			// The adjacency maps stay PARENT -> CHILD, which is what the rest of
			// this file and the BFS below expect. A SUPPORTS relation runs
			// child -> parent, so the ends go in reversed.
			if (!isChallenge) {
				childIdsByClaim[toClaimId].insert(fromClaimId);
				parentIdsByClaim[fromClaimId].insert(toClaimId);
			}

			rendering_info::FullDebateTreeLink* outLink = tree->add_links();
			// Emitted in STORED orientation (parent -> child for support), which
			// is what every consumer of FullDebateTreeLink still expects. The
			// graph generator flips them when building relation-oriented edges.
			outLink->set_from_claim_id(isChallenge ? fromClaimId : toClaimId);
			outLink->set_to_claim_id(isChallenge ? toClaimId : fromClaimId);
			outLink->set_link_type(outType);
			outLink->set_is_challenge(isChallenge);
			outLink->set_link_id(relationId);
			outLink->set_connection(rel.basis());
			outLink->set_creator_id(link.creator_id());
			if (toRelationId > 0) {
				outLink->set_to_relation_id(toRelationId);
			}
		}
	}

	for (int claimId : claimIds) {
		const debate::Claim& claim = collectionProto.claims_by_id().at(claimId);
		rendering_info::FullDebateTreeNode* outNode = tree->add_nodes();
		outNode->set_claim_id(claim.id());
		outNode->set_sentence(claim.sentence());
		outNode->set_creator_id(claim.creator_id());
		outNode->set_voice_id(claim.voice_id());
		outNode->set_voice_camp(claim.voice_camp());
		// Use per-user status for tree nodes
		outNode->set_status(MapClaimStatusForUser(claim, viewer_user_id, viewer_username));

		// Populate per-user status rectangles on tree node
		// Always include at least the viewer's status (default UNDETERMINED if unset)
		{
		    auto statusIt = claim.user_statuses().find(viewer_username);
		    if (statusIt != claim.user_statuses().end()) {
		        // Viewer has an explicit entry — add it
		        rendering_info::UserStatus* us = outNode->add_user_statuses();
		        us->set_username(viewer_username);
		        us->set_status(statusIt->second);
		    } else {
		        // Viewer has no entry — show their default status
		        debate::ClaimStatus defaultStatus = (viewer_user_id == ClaimVoiceId(claim))
		            ? debate::ClaimStatus::TRUE_CLAIM
		            : debate::ClaimStatus::UNDETERMINED;
		        rendering_info::UserStatus* us = outNode->add_user_statuses();
		        us->set_username(viewer_username);
		        us->set_status(defaultStatus);
		    }
		}
		// Add other users' statuses
		for (const auto* s : ordered::Entries(claim.user_statuses())) {
		    if (s->first == viewer_username) continue;  // already added above
		    rendering_info::UserStatus* us = outNode->add_user_statuses();
		    us->set_username(s->first);
		    us->set_status(s->second);
		}

		auto parentIt = parentIdsByClaim.find(claimId);
		if (parentIt != parentIdsByClaim.end()) {
			std::vector<int> parentIds(parentIt->second.begin(), parentIt->second.end());
			std::sort(parentIds.begin(), parentIds.end());
			for (int parentId : parentIds) {
				outNode->add_parent_claim_ids(parentId);
			}
		}

		auto childIt = childIdsByClaim.find(claimId);
		if (childIt != childIdsByClaim.end()) {
			std::vector<int> childIds(childIt->second.begin(), childIt->second.end());
			std::sort(childIds.begin(), childIds.end());
			for (int childId : childIds) {
				outNode->add_child_claim_ids(childId);
			}
		}
	}

	Log::debug(
		"[ParseFullDebateViewInfo] Built full_debate_tree: root_claim_id=" + std::to_string(tree->root_claim_id()) +
		", nodes=" + std::to_string(tree->nodes_size()) +
		", links=" + std::to_string(tree->links_size())
	);

	std::unordered_set<int> addedClaimIds;
	if (rootClaimId != -1) {
		auto rootIt = collectionProto.claims_by_id().find(rootClaimId);
		if (rootIt != collectionProto.claims_by_id().end()) {
			rendering_info::Steps* rootStep = info.add_steps();
			rootStep->set_claim_id(rootClaimId);
			rootStep->set_summary(rootIt->second.sentence());
			addedClaimIds.insert(rootClaimId);
			Log::debug(
				"[ParseFullDebateViewInfo] Added root step: claim_id=" + std::to_string(rootClaimId) +
				", summary=\"" + rootIt->second.sentence() + "\""
			);
		}
	}

	for (const auto& entry : linksById) {
		Log::debug("[ParseFullDebateViewInfo] Inspecting link_id=" + std::to_string(entry.first));
		const debate::Relationship::Link& link = entry.second;
		if (link.link_type() != debate::LinkType::CHALLENGE) {
			continue;
		}

		const int challengeClaimId = link.connect_from();
		if (addedClaimIds.count(challengeClaimId) > 0) {
			Log::debug("[ParseFullDebateViewInfo] Skip duplicate challenge step claim_id=" + std::to_string(challengeClaimId));
			continue;
		}

		auto claimIt = collectionProto.claims_by_id().find(challengeClaimId);
		if (claimIt == collectionProto.claims_by_id().end()) {
			Log::debug("[ParseFullDebateViewInfo] Missing challenge claim_id=" + std::to_string(challengeClaimId) + " in claims_by_id");
			continue;
		}

		rendering_info::Steps* step = info.add_steps();
		step->set_claim_id(challengeClaimId);
		step->set_summary(claimIt->second.sentence());
		addedClaimIds.insert(challengeClaimId);
		Log::debug(
			"[ParseFullDebateViewInfo] Added challenge step from link_id=" + std::to_string(entry.first) +
			": claim_id=" + std::to_string(challengeClaimId) +
			", summary=\"" + claimIt->second.sentence() + "\""
		);
	}

	// Build leaf_paragraph for each step by walking the tree subtree.
	// Build a claim_id -> sentence lookup from collection.
	std::unordered_map<int, std::string> sentenceByClaimId;
	for (const auto& entry : collectionProto.claims_by_id()) {
		sentenceByClaimId[entry.first] = entry.second.sentence();
	}
	// For each step, recursively collect leaf sentences from full_debate_tree.
	for (int i = 0; i < info.steps_size(); ++i) {
		rendering_info::Steps* step = info.mutable_steps(i);
		int stepClaimId = step->claim_id();

		// Collect leaf sentences via DFS using child_claim_ids from tree nodes.
		std::vector<std::string> leafSentences;
		std::vector<int> stack;
		std::unordered_set<int> visited;
		stack.push_back(stepClaimId);
		while (!stack.empty()) {
			int current = stack.back();
			stack.pop_back();
			if (visited.count(current)) continue;
			visited.insert(current);

			// Find this node in the tree to get its children.
			bool hasChildren = false;
			for (const auto& node : info.full_debate_tree().nodes()) {
				if (node.claim_id() == current) {
					if (node.child_claim_ids_size() > 0) {
						hasChildren = true;
						for (int childId : node.child_claim_ids()) {
							if (!visited.count(childId)) {
								stack.push_back(childId);
							}
						}
					}
					break;
				}
			}
			if (!hasChildren) {
				// Leaf node — add its sentence.
				auto it = sentenceByClaimId.find(current);
				if (it != sentenceByClaimId.end()) {
					leafSentences.push_back(it->second);
				}
			}
		}
		// Join leaf sentences into a paragraph.
		std::string paragraph;
		for (size_t j = 0; j < leafSentences.size(); ++j) {
			if (j > 0) paragraph += " ";
			paragraph += leafSentences[j];
		}
		step->set_leaf_paragraph(paragraph);

		Log::debug("[ParseFullDebateViewInfo] step[" + std::to_string(i) + "] claim_id=" + std::to_string(stepClaimId) +
			" leaf_count=" + std::to_string(leafSentences.size()));
	}

	// Build per-user claim status matrix for visualization.
	{
		rendering_info::PerUserClaimStatuses* perUser = info.mutable_per_user_statuses();
		std::map<std::string, std::map<int, debate::ClaimStatus>, ordered::NameLessFn> userMap;
		for (const auto& claimEntry : collectionProto.claims_by_id()) {
			const int claimId = claimEntry.first;
			const debate::Claim& claim = claimEntry.second;
			const auto& statuses = claim.user_statuses();
			for (const auto& s : statuses) {
				userMap[s.first][claimId] = s.second;
			}
		}
		for (const auto& u : userMap) {
			rendering_info::PerUserClaimStatuses::UserClaimView* view = perUser->add_users();
			view->set_username(u.first);
			for (const auto& cs : u.second) {
				(*view->mutable_claim_statuses())[cs.first] = cs.second;
			}
		}
		Log::debug("[ParseFullDebateViewInfo] per_user_statuses: users=" + std::to_string(perUser->users_size()));
	}

	return info;
	}
