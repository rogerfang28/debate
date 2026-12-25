#include "../../../../../utils/BasisRegistry.h"
#include "FullDebatePageGenerator.h"
#include <map>
#include <set>
#include "../../../../LayoutGenerator/ComponentGenerator.h"
#include "../../../../../utils/Log.h"
#include "../../../../../utils/DemoMode.h"
#include "../../../../../utils/AnonymousUser.h"
#include "../../../../../utils/ClaimVoice.h"
#include "../../../../../utils/SubdebateTally.h"
#include "../../../../../utils/CommonGround.h"
#include "../../../../../database/virtualrenderer/VRUserDatabase.h"
#include "user.pb.h"
#include "user_engagement.pb.h"
#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {
debate::ScopeType MapScopeType(rendering_info::ScopeType scopeType) {
    switch (scopeType) {
        case rendering_info::SINGLE_CLAIM:
            return debate::SINGLE_CLAIM;
        case rendering_info::FULL_DEBATE:
            return debate::FULL_DEBATE;
        default:
            return debate::SINGLE_CLAIM;
    }
}

// ClaimStatus is now shared — these are pass-through since both sides use debate::ClaimStatus.
debate::ClaimStatus MapClaimStatus(debate::ClaimStatus status) { return status; }

std::string ClaimStatusToLabel(debate::ClaimStatus status) {
    switch (status) {
        case debate::ClaimStatus::UNDETERMINED:
            return "Undetermined";
        case debate::ClaimStatus::TRUE_CLAIM:
            return "True";
        case debate::ClaimStatus::FALSE_CLAIM:
            return "False";
        default:
            return "Unknown";
    }
}

ui::Component CreateStableActionSlot(
    const std::string& slotId,
    const ui::Component* action,
    const std::string& placeholderId
) {
    ui::Component slot = ComponentGenerator::createContainer(
        slotId,
        "w-full min-w-0",
        "",
        "",
        "",
        "",
        "",
        ""
    );

    if (action != nullptr) {
        ui::Component actionCopy = *action;
        (*actionCopy.mutable_css())["width"] = "100%";
        ComponentGenerator::addChild(&slot, actionCopy);
    } else {
        ui::Component placeholder = ComponentGenerator::createContainer(
            placeholderId,
            "w-full h-10",
            "",
            "",
            "",
            "",
            "",
            ""
        );
        (*placeholder.mutable_css())["visibility"] = "hidden";
        (*placeholder.mutable_css())["pointer-events"] = "none";
        ComponentGenerator::addChild(&slot, placeholder);
    }

    return slot;
}
}

// What the support and challenge forms offer: any claim can start a group by
// taking a subdebate, and under a group nothing else can go.
static std::vector<std::string> LinkKindsFor(const rendering_info::DebatePageRenderingInfo& info) {
    const std::string groupKind = bases::GroupName();
    if (groupKind.empty()) return bases::Names();
    if (info.current_claim_is_group()) return {groupKind};
    std::vector<std::string> kinds = bases::Names();
    kinds.push_back(groupKind);
    return kinds;
}

static user_engagement::DebatingInfo_CurrentDebateAction_ActionType MapDebateAction(rendering_info::DebateActionType actionType) {
    switch (actionType) {
        case rendering_info::VIEWING_CLAIM:
            return user_engagement::DebatingInfo_CurrentDebateAction_ActionType_VIEWING_CLAIM;
        case rendering_info::ADDING_CHILD_CLAIM:
            return user_engagement::DebatingInfo_CurrentDebateAction_ActionType_ADDING_CHILD_CLAIM;
        case rendering_info::CONNECTING_CLAIMS:
            return user_engagement::DebatingInfo_CurrentDebateAction_ActionType_CONNECTING_CLAIMS;
        case rendering_info::CHALLENGING_CLAIM:
            return user_engagement::DebatingInfo_CurrentDebateAction_ActionType_CHALLENGING_CLAIM;
        case rendering_info::EDITING_CLAIM_DESCRIPTION:
            return user_engagement::DebatingInfo_CurrentDebateAction_ActionType_EDITING_CLAIM_DESCRIPTION;
        case rendering_info::EDITING_CLAIM:
            return user_engagement::DebatingInfo_CurrentDebateAction_ActionType_EDITING_CLAIM;
        case rendering_info::REPORTING_CLAIM:
            return user_engagement::DebatingInfo_CurrentDebateAction_ActionType_REPORTING_CLAIM;
        default:
            return user_engagement::DebatingInfo_CurrentDebateAction_ActionType_VIEWING_CLAIM;
    }
}


ui::Page FullDebatePageGenerator::GenerateFullDebatePage(
    const rendering_info::DebatePageRenderingInfo& info,
    const rendering_info::FullDebateViewInfo& fullDebateInfo,
    const user::User& userProto
) {
    // later get user proto from database, for now just get from args
    ui::Page page;
    page.set_page_id("debate");
    page.set_title("Debate View: Debate ID " + std::to_string(userProto.engagement().debating_info().debate_id()) + " | commit: " GIT_COMMIT_HASH);
    ui::Component mainLayout;

    const auto scopeType = userProto.current_scope().scopetype();
    if (scopeType == debate::SINGLE_CLAIM) {
        mainLayout = GenerateSingleClaimLayout();
        Log::info("Generating single claim layout for user " + userProto.username() + " with scope type: " + std::to_string(scopeType));
    } else {
        mainLayout = GenerateSingleClaimLayout();
        Log::warn("Unknown scope type for user " + userProto.username() + ": " + std::to_string(scopeType) + ". Defaulting to single claim layout.");
    }

    // more individual functions for each part
    mainLayout = FillChildClaims(info, userProto, mainLayout);
    mainLayout = FillChallenges(info, userProto, mainLayout);
    mainLayout = FillCurrentClaimSection(info, userProto, mainLayout);
    mainLayout = AddAppropriateButtons(info, userProto, mainLayout);
    mainLayout = AddAppropriateOverlays(info, userProto, mainLayout);

    std::string debateTopicSentence = info.current_claim().sentence();
    if (fullDebateInfo.has_full_debate_tree()) {
        const rendering_info::FullDebateTree& tree = fullDebateInfo.full_debate_tree();
        const int rootClaimId = tree.root_claim_id();
        for (int i = 0; i < tree.nodes_size(); ++i) {
            const rendering_info::FullDebateTreeNode& node = tree.nodes(i);
            if (node.claim_id() == rootClaimId && !node.sentence().empty()) {
                debateTopicSentence = node.sentence();
                break;
            }
        }
    }
    if (debateTopicSentence.empty()) {
        debateTopicSentence = "No debate topic available";
    }

    ui::Component debateTopicBox = ComponentGenerator::createContainer(
        "debateTopicBox",
        "w-full",
        "bg-gray-800",
        "p-4",
        "",
        "border border-gray-700",
        "rounded-lg",
        "max-w-5xl mx-auto"
    );
    ui::Component debateTopicText = ComponentGenerator::createText(
        "debateTopicText",
        "Debate Topic: " + debateTopicSentence,
        "text-base",
        "text-white",
        "font-semibold",
        ""
    );
    ComponentGenerator::addChild(&debateTopicBox, debateTopicText);

    ui::Component pageRoot = ComponentGenerator::createContainer(
        "fullDebateRootLayout",
        "flex flex-col gap-4",
        "bg-gray-900",
        "",
        "",
        "",
        "",
        ""
    );
    ComponentGenerator::addChild(&pageRoot, debateTopicBox);
    ComponentGenerator::addChild(&pageRoot, mainLayout);

    ui::Component* pageLayout = page.add_components();
    pageLayout->CopyFrom(pageRoot);
    return page; // test
}

ui::Component FullDebatePageGenerator::GenerateSingleClaimLayout() {
    // Main layout container
    ui::Component mainLayout = ComponentGenerator::createContainer(
        "mainLayout",
        "",
        "bg-gray-900",
        "p-4",
        "",
        "",
        "",
            "min-h-screen pb-28"
    );

    // Top section container
    ui::Component topSection = ComponentGenerator::createContainer(
        "topSection",
        "flex justify-between items-start",
        "",
        "",
        "mb-8",
        "",
        "",
        ""
    );

    // Left top section - navigation buttons
    ui::Component leftTopSection = ComponentGenerator::createContainer(
        "leftTopSection",
        "flex flex-col gap-2",
        "",
        "",
        "",
        "",
        "",
        ""
    );

    ui::Component seeOverviewButton = ComponentGenerator::createButton(
        "seeOverviewButton",
        "Back to Overview",
        "",
        "bg-emerald-500",
        "hover:bg-emerald-600",
        "text-white",
        "px-4 py-2",
        "rounded",
        "transition-colors text-sm font-semibold ring-2 ring-emerald-300 shadow-lg"
    );
    ComponentGenerator::addChild(&leftTopSection, seeOverviewButton);

    ui::Component goToParentButton = ComponentGenerator::createButton(
        "goToParentButton",
        "Go to Parent",
        "",
        "bg-gray-600",
        "hover:bg-gray-700",
        "text-white",
        "px-4 py-2",
        "rounded",
        "transition-colors text-sm"
    );
    ComponentGenerator::addChild(&leftTopSection, goToParentButton);
    ComponentGenerator::addChild(&topSection, leftTopSection);

    // Focus section (center)
    ui::Component focusSection = ComponentGenerator::createContainer(
        "focusSection",
        "flex-1",
        "",
        "",
        "mx-8",
        "",
        "",
        ""
    );

    ui::Component focusingOnClaim = ComponentGenerator::createContainer(
        "focusingOnClaim",
        "text-center",
        "bg-gray-700",
        "py-4 px-6",
        "",
        "border",
        "rounded",
        ""
    );

    ui::Component focusLabel = ComponentGenerator::createText(
        "focusLabel",
        "Focusing on claim:",
        "text-sm",
        "text-white",
        "",
        "mb-2"
    );
    ComponentGenerator::addChild(&focusingOnClaim, focusLabel);

    ui::Component claimTitleContainer = ComponentGenerator::createContainer(
        "claimTitleContainer",
        "flex items-center justify-center gap-3",
        "",
        "",
        "",
        "",
        "",
        ""
    );

    ui::Component currentClaimTitle = ComponentGenerator::createText(
        "currentClaimTitle",
        "",
        "text-lg",
        "text-white",
        "font-semibold",
        ""
    );
    ComponentGenerator::addChild(&claimTitleContainer, currentClaimTitle);
    ComponentGenerator::addChild(&focusingOnClaim, claimTitleContainer);
    ComponentGenerator::addChild(&focusSection, focusingOnClaim);
    ComponentGenerator::addChild(&topSection, focusSection);

    // Right top section. Its Home button moved to the site header, which
    // LayoutGenerator puts above every page.
    ui::Component rightTopSection = ComponentGenerator::createContainer(
        "rightTopSection",
        "flex flex-col gap-2",
        "",
        "",
        "",
        "",
        "",
        "w-64"
    );

    ComponentGenerator::addChild(&topSection, rightTopSection);
    ComponentGenerator::addChild(&mainLayout, topSection);

    // Content area
    ui::Component contentArea = ComponentGenerator::createContainer(
        "contentArea",
        "flex gap-8",
        "",
        "",
        "",
        "",
        "",
        ""
    );

    // Left content - challenges
    ui::Component leftContent = ComponentGenerator::createContainer(
        "leftContent",
        "",
        "",
        "",
        "",
        "",
        "",
        "w-96"
    );

    ui::Component challengesBox = ComponentGenerator::createContainer(
        "challengesBox",
        "",
        "bg-gray-800",
        "p-6",
        "",
        "border-2 border-gray-700",
        "rounded",
        "min-h-64"
    );

    ui::Component challengesText = ComponentGenerator::createText(
        "challengesText",
        "Challenges:",
        "text-lg",
        "text-white",
        "font-semibold",
        "mb-4"
    );
    ComponentGenerator::addChild(&challengesBox, challengesText);

    ui::Component challengesContainer = ComponentGenerator::createContainer(
        "challengesContainer",
        "flex flex-col gap-3",
        "",
        "",
        "",
        "",
        "",
        ""
    );

    ComponentGenerator::addChild(&challengesBox, challengesContainer);
    ComponentGenerator::addChild(&leftContent, challengesBox);
    ComponentGenerator::addChild(&contentArea, leftContent);

    // Center content
    ui::Component centerContent = ComponentGenerator::createContainer(
        "centerContent",
        "flex-1",
        "",
        "",
        "",
        "",
        "",
        ""
    );

    // Description box
    ui::Component descriptionBox = ComponentGenerator::createContainer(
        "descriptionBox",
        "",
        "bg-gray-800",
        "p-6",
        "mb-8",
        "border-2 border-gray-700",
        "rounded",
        ""
    );

    ui::Component descriptionTitle = ComponentGenerator::createText(
        "descriptionTitle",
        "Claim Description:",
        "text-lg",
        "text-white",
        "font-semibold",
        "mb-4"
    );
    ComponentGenerator::addChild(&descriptionBox, descriptionTitle);

    ui::Component descriptionContent = ComponentGenerator::createText(
        "descriptionContent",
        "",
        "",
        "text-white",
        "",
        "leading-relaxed mb-6"
    );
    ComponentGenerator::addChild(&descriptionBox, descriptionContent);

    ui::Component descriptionActions = ComponentGenerator::createContainer(
        "descriptionActions",
        "flex flex-wrap gap-3",
        "",
        "",
        "",
        "",
        "",
        ""
    );
    ComponentGenerator::addChild(&descriptionBox, descriptionActions);
    ComponentGenerator::addChild(&centerContent, descriptionBox);

    // Child arguments section
    ui::Component childArgumentsSection = ComponentGenerator::createContainer(
        "childArgumentsSection",
        "",
        "bg-gray-800",
        "p-6",
        "",
        "border-2 border-gray-700",
        "rounded",
        "overflow-auto"
    );

    ui::Component childArgumentsTitle = ComponentGenerator::createText(
        "childArgumentsTitle",
        "Proof:",
        "text-lg",
        "text-white",
        "font-semibold",
        "mb-6"
    );
    ComponentGenerator::addChild(&childArgumentsSection, childArgumentsTitle);

    ui::Component childArgumentsGrid = ComponentGenerator::createContainer(
        "childArgumentsGrid",
        "flex flex-wrap items-start gap-4",
        "",
        "",
        "",
        "",
        "",
        ""
    );

    ComponentGenerator::addChild(&childArgumentsSection, childArgumentsGrid);
    ComponentGenerator::addChild(&centerContent, childArgumentsSection);
    ComponentGenerator::addChild(&contentArea, centerContent);

    // Right content - guide and report
    ui::Component rightContent = ComponentGenerator::createContainer(
        "rightContent",
        "",
        "",
        "",
        "mt-16",
        "",
        "",
        "w-80"
    );

    // Container for modify actions (will be filled by AddAppropriateButtons)
    ui::Component modifyActionsContainer = ComponentGenerator::createContainer(
        "modifyActionsContainer",
        "mb-4",
        "",
        "",
        "",
        "",
        "",
        ""
    );
    ComponentGenerator::addChild(&rightContent, modifyActionsContainer);

    if (!demo_mode::disableClaimHistoryGuideAndReport) {
        // Claim History Button
        ui::Component claimHistoryButton = ComponentGenerator::createButton(
            "claimHistoryButton",
            "See Claim History",
            "",
            "bg-purple-600",
            "hover:bg-purple-700",
            "text-white",
            "px-4 py-2",
            "rounded",
            "w-full transition-colors mb-6"
        );
        ComponentGenerator::addChild(&rightContent, claimHistoryButton);

        ui::Component guidanceBox = ComponentGenerator::createContainer(
            "guidanceBox",
            "",
            "bg-gray-800",
            "p-6",
            "mb-6",
            "border-2 border-gray-700",
            "rounded",
            "min-h-64"
        );

        ui::Component guidanceText = ComponentGenerator::createText(
            "guidanceText",
            "Guide:",
            "text-lg",
            "text-white",
            "font-semibold",
            ""
        );
        ComponentGenerator::addChild(&guidanceBox, guidanceText);
        ComponentGenerator::addChild(&rightContent, guidanceBox);

        ui::Component reportSection = ComponentGenerator::createContainer(
            "reportSection",
            "",
            "bg-gray-800",
            "p-6",
            "",
            "border-2 border-gray-700",
            "rounded",
            ""
        );

        ui::Component reportTitle = ComponentGenerator::createText(
            "reportTitle",
            "Think this is wrong? File a claim report.",
            "text-sm",
            "text-white",
            "",
            "mb-6"
        );
        ComponentGenerator::addChild(&reportSection, reportTitle);

        ui::Component reportButton = ComponentGenerator::createButton(
            "reportButton",
            "Report Claim",
            "",
            "bg-red-600",
            "hover:bg-red-700",
            "text-white",
            "px-4 py-2",
            "rounded",
            "w-full transition-colors"
        );
        ComponentGenerator::addChild(&reportSection, reportButton);
        ComponentGenerator::addChild(&rightContent, reportSection);
    }
    ComponentGenerator::addChild(&contentArea, rightContent);
    ComponentGenerator::addChild(&mainLayout, contentArea);

    return mainLayout;
}

ui::Component FullDebatePageGenerator::FillChildClaims(const rendering_info::DebatePageRenderingInfo& info, const user::User& user, ui::Component mainLayout) {
    // Extract data from user
    int currentUserId = user.user_id();
    user_engagement::DebatingInfo debatingInfo = user.engagement().debating_info();
    Log::debug(
        "[DebatePageGenerator] FillChildClaims received: user_links_count=" + std::to_string(debatingInfo.links_size()) +
        ", rendering_links_count=" + std::to_string(info.links_size())
    );
    Log::debug(
        "[DebatePageGenerator] child_claims received=" + std::to_string(info.children_claims_size()) +
        ", current_claim_id=" + std::to_string(debatingInfo.current_claim().id()) +
        ", current_claim_sentence=\"" + debatingInfo.current_claim().sentence() + "\""
    );
    for (int i = 0; i < info.children_claims_size(); i++) {
        const rendering_info::ClaimRenderInfo& childClaim = info.children_claims(i);
        Log::debug(
            "[DebatePageGenerator] child_claim[" + std::to_string(i) + "] id=" + std::to_string(childClaim.id()) +
            ", sentence=\"" + childClaim.sentence() + "\"" +
            ", creator_id=" + std::to_string(childClaim.creator_id()) +
            ", status=" + std::to_string(childClaim.status())
        );
    }
    for (int i = 0; i < debatingInfo.links_size(); ++i) {
        const user_engagement::LinkInfo& link = debatingInfo.links(i);
        Log::debug(
            "[DebatePageGenerator] user link[" + std::to_string(i) + "] id=" + std::to_string(link.id()) +
            ", from=" + std::to_string(link.connect_from()) +
            ", to=" + std::to_string(link.connect_to()) +
            ", creator_id=" + std::to_string(link.creator_id()) +
            ", connection=\"" + link.connection() + "\""
        );
    }
    for (int i = 0; i < info.links_size(); ++i) {
        const rendering_info::LinkRenderInfo& link = info.links(i);
        Log::debug(
            "[DebatePageGenerator] rendering_info link[" + std::to_string(i) + "] id=" + std::to_string(link.id()) +
            ", from=" + std::to_string(link.connect_from()) +
            ", to=" + std::to_string(link.connect_to()) +
            ", creator_id=" + std::to_string(link.creator_id()) +
            ", connection=\"" + link.connection() + "\""
        );
    }
    Log::info("[DebatePageGenerator] Connecting Info: " + std::string(debatingInfo.connecting_info().connecting() ? "true" : "false") + 
              ", fromClaimId=" + std::to_string(debatingInfo.connecting_info().from_claim_id()) + 
              ", toClaimId=" + std::to_string(debatingInfo.connecting_info().to_claim_id()) + 
              ", openedConnectModal=" + std::string(debatingInfo.connecting_info().opened_connect_modal() ? "true" : "false"));
    int currentClaimId = debatingInfo.current_claim().id();
    std::string claim = debatingInfo.current_claim().sentence();
    Log::info(
        "[DebatePageGenerator] FillChildClaims state: currentUserId=" + std::to_string(currentUserId) +
        ", currentClaimId=" + std::to_string(currentClaimId) +
        ", currentAction=" + std::to_string(debatingInfo.current_debate_action().action_type()) +
        ", modifyingCurrentClaim=" + std::string(debatingInfo.modifying_current_claim() ? "true" : "false") +
        ", connecting=" + std::string(debatingInfo.connecting_info().connecting() ? "true" : "false") +
        ", fromClaimId=" + std::to_string(debatingInfo.connecting_info().from_claim_id()) +
        ", toClaimId=" + std::to_string(debatingInfo.connecting_info().to_claim_id()) +
        ", openedConnectModal=" + std::string(debatingInfo.connecting_info().opened_connect_modal() ? "true" : "false")
    );
    
    std::vector<std::tuple<std::string,std::string,int,debate::ClaimStatus,std::vector<rendering_info::UserStatus>>> childClaimInfo; // id, sentence, creator_id, status, user_statuses
    for (int i = 0; i < info.children_claims_size(); i++) {
        const rendering_info::ClaimRenderInfo& childClaim = info.children_claims(i);
        std::vector<rendering_info::UserStatus> userStatuses;
        for (int j = 0; j < childClaim.user_statuses_size(); j++) {
            userStatuses.push_back(childClaim.user_statuses(j));
        }
        childClaimInfo.push_back({std::to_string(childClaim.id()), childClaim.sentence(), childClaim.creator_id(), childClaim.status(), userStatuses});
    }
    Log::debug("[DebatePageGenerator] prepared childClaimInfo count=" + std::to_string(childClaimInfo.size()));
    for (size_t i = 0; i < childClaimInfo.size(); i++) {
        Log::debug(
            "[DebatePageGenerator] prepared childClaimInfo[" + std::to_string(i) + "] id=" + std::get<0>(childClaimInfo[i]) +
            ", sentence=\"" + std::get<1>(childClaimInfo[i]) + "\"" +
            ", creator_id=" + std::to_string(std::get<2>(childClaimInfo[i])) +
            ", status=" + std::to_string(std::get<3>(childClaimInfo[i]))
        );
    }
    
    std::vector<std::tuple<std::string, std::string, std::string, std::string>> linkInfo;
    for (int i = 0; i < info.links_size(); i++) {
        const rendering_info::LinkRenderInfo& link = info.links(i);
        linkInfo.push_back({std::to_string(link.id()), std::to_string(link.connect_from()), std::to_string(link.connect_to()), link.connection()});
    }
    Log::debug("[DebatePageGenerator] prepared linkInfo count=" + std::to_string(linkInfo.size()));
    
    bool connecting = debatingInfo.connecting_info().connecting();
    std::string fromClaimId = std::to_string(debatingInfo.connecting_info().from_claim_id());
    
    std::vector<int> currentChallengedClaimIds;
    std::vector<int> currentChallengedLinkIds;
    for (int i = 0; i < debatingInfo.challenging_info().claim_ids_size(); i++) {
        currentChallengedClaimIds.push_back(debatingInfo.challenging_info().claim_ids(i));
    }
    for (int i = 0; i < debatingInfo.challenging_info().link_ids_size(); i++) {
        currentChallengedLinkIds.push_back(debatingInfo.challenging_info().link_ids(i));
    }
    
    // Check if we're in challenging mode
    bool challengingClaim = (debatingInfo.current_debate_action().action_type() == 
                            user_engagement::DebatingInfo_CurrentDebateAction_ActionType_CHALLENGING_CLAIM);
    
    // Check if user is in modify mode
    bool modifyingCurrentClaim = debatingInfo.modifying_current_claim();

    if (anonymous_user::IsReadOnlyViewer(user.username())) {
        challengingClaim = false;
        modifyingCurrentClaim = false;
    }

    // Find the childArgumentsGrid container within mainLayout
    ui::Component* childArgumentsGrid = nullptr;
    
    // Navigate: mainLayout -> contentArea -> centerContent -> childArgumentsSection -> childArgumentsGrid
    for (int i = 0; i < mainLayout.children_size(); i++) {
        ui::Component* contentArea = mainLayout.mutable_children(i);
        if (contentArea->id() == "contentArea") {
            for (int j = 0; j < contentArea->children_size(); j++) {
                ui::Component* centerContent = contentArea->mutable_children(j);
                if (centerContent->id() == "centerContent") {
                    for (int k = 0; k < centerContent->children_size(); k++) {
                        ui::Component* childArgumentsSection = centerContent->mutable_children(k);
                        if (childArgumentsSection->id() == "childArgumentsSection") {
                            for (int l = 0; l < childArgumentsSection->children_size(); l++) {
                                ui::Component* grid = childArgumentsSection->mutable_children(l);
                                if (grid->id() == "childArgumentsGrid") {
                                    childArgumentsGrid = grid;
                                    break;
                                }
                            }
                            break;
                        }
                    }
                    break;
                }
            }
            break;
        }
    }

    if (childArgumentsGrid == nullptr) {
        return mainLayout;
    }

    // Populate child claims
    for (size_t i = 0; i < childClaimInfo.size(); i++) {
        std::string claimId = std::get<0>(childClaimInfo[i]);
        std::string claimSentence = std::get<1>(childClaimInfo[i]);
        int claimCreatorId = std::get<2>(childClaimInfo[i]);
        debate::ClaimStatus claimStatus = std::get<3>(childClaimInfo[i]);
        bool userOwnsChildClaim = (currentUserId == claimCreatorId);
        Log::debug(
            "[DebatePageGenerator] Rendering child claim: id=" + claimId +
            ", creatorId=" + std::to_string(claimCreatorId) +
            ", userOwnsChildClaim=" + std::string(userOwnsChildClaim ? "true" : "false") +
            ", modifyingCurrentClaim=" + std::string(modifyingCurrentClaim ? "true" : "false") +
            ", connecting=" + std::string(connecting ? "true" : "false") +
            ", fromClaimId=" + fromClaimId
        );
        
        // Determine border color based on status
        std::string borderColor;
        switch (claimStatus) {
            case debate::ClaimStatus::FALSE_CLAIM:
                borderColor = "border-2 border-red-500";
                break;
            case debate::ClaimStatus::TRUE_CLAIM:
                borderColor = "border-2 border-green-500";
                break;
            case debate::ClaimStatus::UNDETERMINED:
                borderColor = "border-2 border-gray-600";
                break;
            default:
                borderColor = "border-2 border-purple-700"; // unknown status
                break;
        }

        // Determine status label text and matching text color
        std::string statusText;
        std::string statusTextColor;
        switch (claimStatus) {
            case debate::ClaimStatus::FALSE_CLAIM:
                statusText = "False";
                statusTextColor = "text-red-500";
                break;
            case debate::ClaimStatus::TRUE_CLAIM:
                statusText = "True";
                statusTextColor = "text-green-500";
                break;
            case debate::ClaimStatus::UNDETERMINED:
                statusText = "Undetermined";
                statusTextColor = "text-gray-400";
                break;
            default:
                statusText = "Unknown";
                statusTextColor = "text-purple-500";
                break;
        }
        
        std::string nodeId = "childNode_" + claimId;
        ui::Component childNode = ComponentGenerator::createContainer(
            nodeId,
            "",
            "bg-gray-700",
            "p-4",
            "",
            borderColor,
            "rounded",
            "w-80 flex-shrink-0"
        );

        ui::Component childNodeTitle = ComponentGenerator::createText(
            nodeId + "Title",
            claimSentence,
            "",
            "text-white",
            "",
            "mb-3"
        );
        ComponentGenerator::addChild(&childNode, childNodeTitle);

        // Display connections from this claim
        for (const auto& link : linkInfo) {
            if (std::get<1>(link) == claimId) {
                // This claim has a connection - find the target claim sentence
                std::string targetSentence = "";
                std::string linkId = std::get<0>(link);
                std::string targetId = std::get<2>(link);
                std::string connection = std::get<3>(link);
                
                // Check if target is current claim
                if ((targetId) == std::to_string(currentClaimId)) {
                    targetSentence = claim;
                } else {
                    // Search in child claims
                    for (const auto& childClaim : childClaimInfo) {
                        if (std::get<0>(childClaim) == targetId) {
                            targetSentence = std::get<1>(childClaim);
                            break;
                        }
                    }
                }
                
                // Create link container with border and background
                ui::Component linkContainer = ComponentGenerator::createContainer(
                    nodeId + "_linkContainer_" + linkId,
                    "flex justify-between items-start",
                    "bg-purple-900/30",
                    "p-2",
                    "mb-2",
                    "border border-purple-500",
                    "rounded",
                    ""
                );

                // Text container for the link info
                ui::Component linkTextContainer = ComponentGenerator::createContainer(
                    nodeId + "_linkTextContainer_" + linkId,
                    "flex-1",
                    "",
                    "",
                    "",
                    "",
                    "",
                    ""
                );

                // Create "Connects to:" text
                ui::Component connectsToLabel = ComponentGenerator::createText(
                    nodeId + "_connectsToLabel_" + linkId,
                    "Connects to: " + targetSentence,
                    "text-xs",
                    "text-purple-300",
                    "",
                    ""
                );
                ComponentGenerator::addChild(&linkTextContainer, connectsToLabel);

                // Create "Connection:" text
                ui::Component connectionLabel = ComponentGenerator::createText(
                    nodeId + "_connectionLabel_" + linkId,
                    "Connection: " + connection,
                    "text-xs",
                    "text-purple-300",
                    "",
                    ""
                );
                ComponentGenerator::addChild(&linkTextContainer, connectionLabel);

                ComponentGenerator::addChild(&linkContainer, linkTextContainer);

                // Button container for link actions
                ui::Component linkButtonContainer = ComponentGenerator::createContainer(
                    nodeId + "_linkButtonContainer_" + linkId,
                    "grid grid-cols-2 gap-1",
                    "",
                    "",
                    "",
                    "",
                    "",
                    ""
                );

                // Delete link button - only show if user owns the child claim (the "from" claim) and is modifying
                ui::Component deleteLinkButton;
                bool hasDeleteLinkButton = false;
                if (userOwnsChildClaim && modifyingCurrentClaim) {
                    deleteLinkButton = ComponentGenerator::createButton(
                        "deleteLinkButton_" + linkId,
                        "Delete",
                        "",
                        "bg-red-600",
                        "hover:bg-red-700",
                        "text-white",
                        "px-2 py-1",
                        "rounded",
                        "w-full transition-colors text-xs"
                    );
                    hasDeleteLinkButton = true;
                }

                // Challenge buttons - show if user is challenging claim
                ui::Component challengeLinkButton;
                bool hasChallengeLinkButton = false;
                if (challengingClaim) {
                    // Check if this link is in the current challenge
                    bool linkInChallenge = std::find(currentChallengedLinkIds.begin(), 
                                                     currentChallengedLinkIds.end(), 
                                                     std::stoi(linkId)) != currentChallengedLinkIds.end();
                    
                    if (linkInChallenge) {
                        challengeLinkButton = ComponentGenerator::createButton(
                            "removeLinkFromChallengeButton_" + linkId,
                            "Remove from Challenge",
                            "",
                            "bg-orange-600",
                            "hover:bg-orange-700",
                            "text-white",
                            "px-2 py-1",
                            "rounded",
                            "w-full transition-colors text-xs"
                        );
                        hasChallengeLinkButton = true;
                    } else {
                        challengeLinkButton = ComponentGenerator::createButton(
                            "addLinkToChallengeButton_" + linkId,
                            "Add to Challenge",
                            "",
                            "bg-orange-600",
                            "hover:bg-orange-700",
                            "text-white",
                            "px-2 py-1",
                            "rounded",
                            "w-full transition-colors text-xs"
                        );
                        hasChallengeLinkButton = true;
                    }
                }

                ComponentGenerator::addChild(
                    &linkButtonContainer,
                    CreateStableActionSlot(
                        nodeId + "_linkDeleteSlot_" + linkId,
                        hasDeleteLinkButton ? &deleteLinkButton : nullptr,
                        nodeId + "_linkDeleteSlotPlaceholder_" + linkId
                    )
                );
                ComponentGenerator::addChild(
                    &linkButtonContainer,
                    CreateStableActionSlot(
                        nodeId + "_linkChallengeSlot_" + linkId,
                        hasChallengeLinkButton ? &challengeLinkButton : nullptr,
                        nodeId + "_linkChallengeSlotPlaceholder_" + linkId
                    )
                );

                ComponentGenerator::addChild(&linkContainer, linkButtonContainer);
                ComponentGenerator::addChild(&childNode, linkContainer);
            }
        }

        ui::Component childNodeButtonContainer = ComponentGenerator::createContainer(
            nodeId + "ButtonContainer",
            "grid grid-cols-2 gap-2",
            "",
            "",
            "",
            "",
            "",
            ""
        );

        ui::Component childNodeButton = ComponentGenerator::createButton(
            "viewChildNodeButton_" + claimId,
            "View Claim",
            "",
            "bg-blue-600",
            "hover:bg-blue-700",
            "text-white",
            "px-4 py-2",
            "rounded",
            "w-full transition-colors text-sm"
        );
        ComponentGenerator::addChild(
            &childNodeButtonContainer,
            CreateStableActionSlot(
                nodeId + "_viewClaimSlot",
                &childNodeButton,
                nodeId + "_viewClaimSlotPlaceholder"
            )
        );

        // Challenge buttons - show if user is challenging claim
        ui::Component claimChallengeButton;
        bool hasClaimChallengeButton = false;
        if (challengingClaim) {
            // Check if this claim is in the current challenge
            bool claimInChallenge = std::find(currentChallengedClaimIds.begin(), 
                                             currentChallengedClaimIds.end(), 
                                             std::stoi(claimId)) != currentChallengedClaimIds.end();
            
            if (claimInChallenge) {
                claimChallengeButton = ComponentGenerator::createButton(
                    "removeClaimFromChallengeButton_" + claimId,
                    "Remove from Challenge",
                    "",
                    "bg-orange-600",
                    "hover:bg-orange-700",
                    "text-white",
                    "px-4 py-2",
                    "rounded",
                    "w-full transition-colors text-sm"
                );
                hasClaimChallengeButton = true;
            } else {
                claimChallengeButton = ComponentGenerator::createButton(
                    "addClaimToChallengeButton_" + claimId,
                    "Add to Challenge",
                    "",
                    "bg-orange-600",
                    "hover:bg-orange-700",
                    "text-white",
                    "px-4 py-2",
                    "rounded",
                    "w-full transition-colors text-sm"
                );
                hasClaimChallengeButton = true;
            }
        }

        ComponentGenerator::addChild(
            &childNodeButtonContainer,
            CreateStableActionSlot(
                nodeId + "_claimChallengeSlot",
                hasClaimChallengeButton ? &claimChallengeButton : nullptr,
                nodeId + "_claimChallengeSlotPlaceholder"
            )
        );

        // Only show connection and delete buttons if user owns the claim and is modifying
        Log::debug("[DebatePageGenerator] userOwnsChildClaim=" + std::string(userOwnsChildClaim ? "true" : "false") + ", modifyingCurrentClaim=" + std::string(modifyingCurrentClaim ? "true" : "false") + ", connecting=" + std::string(connecting ? "true" : "false"));
        ui::Component connectionActionButton;
        bool hasConnectionActionButton = false;
        ui::Component deleteChildClaimButton;
        bool hasDeleteChildClaimButton = false;
        if (userOwnsChildClaim && modifyingCurrentClaim) {
            // TODO remove: was used for user manual linking claims (Connect From/To/Cancel buttons disabled for now)

            Log::debug("[DebatePageGenerator] Child claim " + claimId + " rendering Delete button alongside connection controls");
            deleteChildClaimButton = ComponentGenerator::createButton(
                "deleteChildClaimButton_" + claimId,
                "Delete",
                "",
                "bg-red-600",
                "hover:bg-red-700",
                "text-white",
                "px-4 py-2",
                "rounded",
                "w-full transition-colors text-sm"
            );
            hasDeleteChildClaimButton = true;
        }

        ComponentGenerator::addChild(
            &childNodeButtonContainer,
            CreateStableActionSlot(
                nodeId + "_connectionActionSlot",
                hasConnectionActionButton ? &connectionActionButton : nullptr,
                nodeId + "_connectionActionSlotPlaceholder"
            )
        );
        ComponentGenerator::addChild(
            &childNodeButtonContainer,
            CreateStableActionSlot(
                nodeId + "_deleteChildClaimSlot",
                hasDeleteChildClaimButton ? &deleteChildClaimButton : nullptr,
                nodeId + "_deleteChildClaimSlotPlaceholder"
            )
        );

        ComponentGenerator::addChild(&childNode, childNodeButtonContainer);
        ComponentGenerator::addChild(childArgumentsGrid, childNode);
    }

    return mainLayout;
}
ui::Component FullDebatePageGenerator::FillChallenges(const rendering_info::DebatePageRenderingInfo& info, const user::User& user, ui::Component mainLayout){
    // Extract data
    int currentUserId = user.user_id();
    
    std::vector<std::tuple<std::string, std::string, int, int>> challengesInfo;
    for (int i = 0; i < info.current_challenges_size(); i++) {
        const rendering_info::ChallengeRenderInfo& challenge = info.current_challenges(i);
        challengesInfo.push_back({std::to_string(challenge.id()), challenge.sentence(), challenge.creator_id(), challenge.challenge_link_id()});
    }

    // Find challengesContainer
    ui::Component* challengesContainer = nullptr;
    for (int i = 0; i < mainLayout.children_size(); i++) {
        ui::Component* contentArea = mainLayout.mutable_children(i);
        if (contentArea->id() == "contentArea") {
            for (int j = 0; j < contentArea->children_size(); j++) {
                ui::Component* leftContent = contentArea->mutable_children(j);
                if (leftContent->id() == "leftContent") {
                    for (int k = 0; k < leftContent->children_size(); k++) {
                        ui::Component* challengesBox = leftContent->mutable_children(k);
                        if (challengesBox->id() == "challengesBox") {
                            for (int l = 0; l < challengesBox->children_size(); l++) {
                                ui::Component* container = challengesBox->mutable_children(l);
                                if (container->id() == "challengesContainer") {
                                    challengesContainer = container;
                                    break;
                                }
                            }
                            break;
                        }
                    }
                    break;
                }
            }
            break;
        }
    }

    if (challengesContainer == nullptr) {
        return mainLayout;
    }

    // Populate challenges
    for (const auto& challenge : challengesInfo) {
        std::string challengedClaimId = std::get<0>(challenge);
        std::string challengeSentence = std::get<1>(challenge);
        int challengeCreatorId = std::get<2>(challenge);
        int challengeLinkId = std::get<3>(challenge);
        bool userOwnsChallenge = (currentUserId == challengeCreatorId);
        
        // Determine colors — challenges no longer have their own status.
        std::string bgColor = "bg-blue-600";
        std::string borderColor = "border-2 border-blue-500";
        std::string buttonBgColor = "bg-blue-700";
        std::string buttonHoverColor = "hover:bg-blue-800";
        std::string statusText = "Active";
        std::string statusTextColor = "text-blue-300";
        
        ui::Component challengeNode = ComponentGenerator::createContainer(
            "challengeNode_" + challengedClaimId,
            "",
            bgColor,
            "p-4",
            "",
            borderColor,
            "rounded",
            ""
        );

        // Status label above the challenge sentence
        ui::Component statusLabel = ComponentGenerator::createText(
            "challengeStatus_" + challengedClaimId,
            "Status: " + statusText,
            "text-xs",
            statusTextColor,
            "font-semibold",
            "mb-2"
        );
        ComponentGenerator::addChild(&challengeNode, statusLabel);

        ui::Component challengeSentenceText = ComponentGenerator::createText(
            "challengeSentence_" + challengedClaimId,
            challengeSentence,
            "",
            "text-white",
            "",
            "mb-3"
        );
        ComponentGenerator::addChild(&challengeNode, challengeSentenceText);

        ui::Component challengeButtonContainer = ComponentGenerator::createContainer(
            "challengeButtonContainer_" + challengedClaimId,
            "grid grid-cols-2 gap-2",
            "",
            "",
            "",
            "",
            "",
            ""
        );

        ui::Component viewChallengeButton = ComponentGenerator::createButton(
            "viewChallengeButton_" + challengedClaimId,
            "View Challenged Claim",
            "",
            buttonBgColor,
            buttonHoverColor,
            "text-white",
            "px-4 py-2",
            "rounded",
            "w-full transition-colors text-sm"
        );
        ComponentGenerator::addChild(
            &challengeButtonContainer,
            CreateStableActionSlot(
                "challengeViewSlot_" + challengedClaimId,
                &viewChallengeButton,
                "challengeViewSlotPlaceholder_" + challengedClaimId
            )
        );

        // Concede button: visible when the current user's claim is being challenged
        // (i.e., user is the defender, not the attacker)
        if (!userOwnsChallenge && !anonymous_user::IsReadOnlyViewer(user.username())) {
            ui::Component concedeButton = ComponentGenerator::createButton(
                "concedeChallengeButton_" + std::to_string(challengeLinkId),
                "Concede",
                "",
                "bg-red-700",
                "hover:bg-red-800",
                "text-white",
                "px-4 py-2",
                "rounded",
                "w-full transition-colors text-sm"
            );
            ComponentGenerator::addChild(
                &challengeButtonContainer,
                CreateStableActionSlot(
                    "challengeConcedeSlot_" + challengedClaimId,
                    &concedeButton,
                    "challengeConcedeSlotPlaceholder_" + challengedClaimId
                )
            );
        } else {
            ui::Component concedeSpacer = ComponentGenerator::createText(
                "concedeSpacer_" + challengedClaimId,
                "",
                "hidden"
            );
            ComponentGenerator::addChild(
                &challengeButtonContainer,
                CreateStableActionSlot(
                    "challengeConcedeSlot_" + challengedClaimId,
                    &concedeSpacer,
                    "challengeConcedeSlotPlaceholder_" + challengedClaimId
                )
            );
        }

        ui::Component deleteChallengeButton;
        bool hasDeleteChallengeButton = false;

        if (userOwnsChallenge && !anonymous_user::IsReadOnlyViewer(user.username())) {
            deleteChallengeButton = ComponentGenerator::createButton(
                "deleteChallengeButton_" + challengedClaimId,
                "Delete",
                "",
                "bg-red-600",
                "hover:bg-red-700",
                "text-white",
                "px-4 py-2",
                "rounded",
                "w-full transition-colors text-sm"
            );
            hasDeleteChallengeButton = true;
        }

        ComponentGenerator::addChild(
            &challengeButtonContainer,
            CreateStableActionSlot(
                "challengeDeleteSlot_" + challengedClaimId,
                hasDeleteChallengeButton ? &deleteChallengeButton : nullptr,
                "challengeDeleteSlotPlaceholder_" + challengedClaimId
            )
        );

        ComponentGenerator::addChild(
            &challengeButtonContainer,
            CreateStableActionSlot(
                "challengeSpacerSlot_" + challengedClaimId,
                nullptr,
                "challengeSpacerSlotPlaceholder_" + challengedClaimId
            )
        );

        ComponentGenerator::addChild(&challengeNode, challengeButtonContainer);
        ComponentGenerator::addChild(challengesContainer, challengeNode);
    }

    return mainLayout;
}
ui::Component FullDebatePageGenerator::FillCurrentClaimSection(const rendering_info::DebatePageRenderingInfo& info, const user::User& user, ui::Component mainLayout){
    // Extract data
    int currentUserId = user.user_id();
    user_engagement::DebatingInfo debatingInfo = user.engagement().debating_info();
    int currentClaimCreatorId = debatingInfo.current_claim().creator_id();
    bool modifyingCurrentClaim = debatingInfo.modifying_current_claim();
    std::string claim = debatingInfo.current_claim().sentence();
    std::string currentClaimDescription = debatingInfo.current_claim_description();
    
    bool editingDescription = (debatingInfo.current_debate_action().action_type() == 
                               user_engagement::DebatingInfo_CurrentDebateAction_ActionType_EDITING_CLAIM_DESCRIPTION);
    bool editingClaim = (debatingInfo.current_debate_action().action_type() == 
                         user_engagement::DebatingInfo_CurrentDebateAction_ActionType_EDITING_CLAIM);

    if (anonymous_user::IsReadOnlyViewer(user.username())) {
        modifyingCurrentClaim = false;
        editingDescription = false;
        editingClaim = false;
    }

    // Update the current claim title in focusingOnClaim
    for (int i = 0; i < mainLayout.children_size(); i++) {
        ui::Component* topSection = mainLayout.mutable_children(i);
        if (topSection->id() == "topSection") {
            for (int j = 0; j < topSection->children_size(); j++) {
                ui::Component* focusSection = topSection->mutable_children(j);
                if (focusSection->id() == "focusSection") {
                    for (int k = 0; k < focusSection->children_size(); k++) {
                        ui::Component* focusingOnClaim = focusSection->mutable_children(k);
                        if (focusingOnClaim->id() == "focusingOnClaim") {
                            for (int l = 0; l < focusingOnClaim->children_size(); l++) {
                                ui::Component* claimTitleContainer = focusingOnClaim->mutable_children(l);
                                if (claimTitleContainer->id() == "claimTitleContainer") {
                                    // Clear existing children
                                    claimTitleContainer->clear_children();
                                    
                                    if (editingClaim) {
                                        // Show input for editing claim title
                                        ui::Component editClaimInput = ComponentGenerator::createInput(
                                            "editClaimInput",
                                            claim,
                                            "claimTitle",
                                            "bg-gray-700",
                                            "text-white",
                                            "border-gray-600",
                                            "p-2",
                                            "rounded",
                                            "text-lg font-semibold flex-1"
                                        );
                                        ComponentGenerator::addChild(claimTitleContainer, editClaimInput);
                                        
                                        // Add save/cancel buttons
                                        ui::Component saveClaimButton = ComponentGenerator::createButton(
                                            "saveClaimButton",
                                            "Save",
                                            "",
                                            "bg-green-600",
                                            "hover:bg-green-700",
                                            "text-white",
                                            "px-3 py-1",
                                            "rounded",
                                            "transition-colors text-sm ml-2"
                                        );
                                        ComponentGenerator::addChild(claimTitleContainer, saveClaimButton);
                                        
                                        ui::Component cancelEditClaimButton = ComponentGenerator::createButton(
                                            "cancelEditClaimButton",
                                            "Cancel",
                                            "",
                                            "bg-gray-600",
                                            "hover:bg-gray-700",
                                            "text-white",
                                            "px-3 py-1",
                                            "rounded",
                                            "transition-colors text-sm ml-2"
                                        );
                                        ComponentGenerator::addChild(claimTitleContainer, cancelEditClaimButton);
                                    } else {
                                        // Show normal title text
                                        ui::Component currentClaimTitle = ComponentGenerator::createText(
                                            "currentClaimTitle",
                                            claim,
                                            "text-lg",
                                            "text-white",
                                            "font-semibold",
                                            ""
                                        );
                                        ComponentGenerator::addChild(claimTitleContainer, currentClaimTitle);
                                        
                                        // Add edit button if user owns the claim and is in modify mode
                                        if (currentUserId == currentClaimCreatorId && modifyingCurrentClaim) {
                                            ui::Component editClaimButton = ComponentGenerator::createButton(
                                                "editClaimButton",
                                                "Edit",
                                                "",
                                                "bg-yellow-600",
                                                "hover:bg-yellow-700",
                                                "text-white",
                                                "px-3 py-1",
                                                "rounded",
                                                "transition-colors text-sm ml-3"
                                            );
                                            ComponentGenerator::addChild(claimTitleContainer, editClaimButton);
                                        }
                                    }
                                    break;
                                }
                            }
                            break;
                        }
                    }
                    break;
                }
            }
            break;
        }
    }

    // Find descriptionContent and update it (or replace with input if editing)
    for (int i = 0; i < mainLayout.children_size(); i++) {
        ui::Component* contentArea = mainLayout.mutable_children(i);
        if (contentArea->id() == "contentArea") {
            for (int j = 0; j < contentArea->children_size(); j++) {
                ui::Component* centerContent = contentArea->mutable_children(j);
                if (centerContent->id() == "centerContent") {
                    for (int k = 0; k < centerContent->children_size(); k++) {
                        ui::Component* descriptionBox = centerContent->mutable_children(k);
                        if (descriptionBox->id() == "descriptionBox") {
                            // Find and update/replace description content
                            for (int l = 0; l < descriptionBox->children_size(); l++) {
                                ui::Component* child = descriptionBox->mutable_children(l);
                                if (child->id() == "descriptionContent") {
                                    if (editingDescription) {
                                        // Replace text with input field
                                        child->Clear();
                                        *child = ComponentGenerator::createInput(
                                            "editDescriptionInput",
                                            currentClaimDescription,
                                            "description",
                                            "bg-gray-700",
                                            "text-white",
                                            "border-gray-600",
                                            "p-3",
                                            "rounded",
                                            "w-full mb-6 h-32"
                                        );
                                    } else {
                                        // Just set the text
                                        child->set_text(currentClaimDescription);
                                    }
                                    break;
                                }
                            }
                            
                            // Update description actions based on editing state
                            for (int l = 0; l < descriptionBox->children_size(); l++) {
                                ui::Component* descriptionActions = descriptionBox->mutable_children(l);
                                if (descriptionActions->id() == "descriptionActions") {
                                    descriptionActions->clear_children();
                                    
                                    if (editingDescription) {
                                        // Show cancel and save buttons
                                        ui::Component cancelEditButton = ComponentGenerator::createButton(
                                            "cancelEditDescriptionButton",
                                            "Cancel",
                                            "",
                                            "bg-gray-600",
                                            "hover:bg-gray-700",
                                            "text-white",
                                            "px-4 py-2",
                                            "rounded",
                                            "transition-colors text-sm"
                                        );
                                        ComponentGenerator::addChild(descriptionActions, cancelEditButton);

                                        ui::Component saveDescriptionButton = ComponentGenerator::createButton(
                                            "saveDescriptionButton",
                                            "Save",
                                            "",
                                            "bg-green-600",
                                            "hover:bg-green-700",
                                            "text-white",
                                            "px-4 py-2",
                                            "rounded",
                                            "transition-colors text-sm"
                                        );
                                        ComponentGenerator::addChild(descriptionActions, saveDescriptionButton);
                                    }
                                    // Otherwise buttons are added by AddAppropriateButtons
                                    break;
                                }
                            }
                            break;
                        }
                    }
                    break;
                }
            }
            break;
        }
    }

    return mainLayout;
}
ui::Component FullDebatePageGenerator::AddAppropriateButtons(const rendering_info::DebatePageRenderingInfo& info, const user::User& user, ui::Component mainLayout){
    // Extract data
    int currentUserId = user.user_id();
    user_engagement::DebatingInfo debatingInfo = user.engagement().debating_info();
    int currentClaimCreatorId = debatingInfo.current_claim().creator_id();
    bool isChallenge = info.is_challenge_debate();
    bool modifyingCurrentClaim = debatingInfo.modifying_current_claim();
    
    // Check if we're in editing mode - if so, buttons are already added by FillCurrentClaimSection
    bool editingDescription = (debatingInfo.current_debate_action().action_type() == 
                               user_engagement::DebatingInfo_CurrentDebateAction_ActionType_EDITING_CLAIM_DESCRIPTION);
    bool editingClaim = (debatingInfo.current_debate_action().action_type() == 
                         user_engagement::DebatingInfo_CurrentDebateAction_ActionType_EDITING_CLAIM);
    
    // Check if user is challenging (action type is CHALLENGING_CLAIM)
    bool challengingClaim = (debatingInfo.current_debate_action().action_type() == 
                            user_engagement::DebatingInfo_CurrentDebateAction_ActionType_CHALLENGING_CLAIM);

    // Add Modify Claim buttons to rightContent
    for (int i = 0; i < mainLayout.children_size(); i++) {
        ui::Component* contentArea = mainLayout.mutable_children(i);
        if (contentArea->id() == "contentArea") {
            for (int j = 0; j < contentArea->children_size(); j++) {
                ui::Component* rightContent = contentArea->mutable_children(j);
                if (rightContent->id() == "rightContent") {
                    for (int k = 0; k < rightContent->children_size(); k++) {
                        ui::Component* modifyActionsContainer = rightContent->mutable_children(k);
                        if (modifyActionsContainer->id() == "modifyActionsContainer") {
                            if (modifyingCurrentClaim && !anonymous_user::IsReadOnlyViewer(user.username())) {
                                // Show Cancel and Submit buttons
                                ui::Component cancelModifyButton = ComponentGenerator::createButton(
                                    "cancelModifyClaimButton",
                                    "Cancel",
                                    "",
                                    "bg-gray-600",
                                    "hover:bg-gray-700",
                                    "text-white",
                                    "px-4 py-2",
                                    "rounded",
                                    "w-full transition-colors mb-2"
                                );
                                ComponentGenerator::addChild(modifyActionsContainer, cancelModifyButton);

                                ui::Component submitModifyButton = ComponentGenerator::createButton(
                                    "submitModifyClaimButton",
                                    "Submit",
                                    "",
                                    "bg-green-600",
                                    "hover:bg-green-700",
                                    "text-white",
                                    "px-4 py-2",
                                    "rounded",
                                    "w-full transition-colors"
                                );
                                ComponentGenerator::addChild(modifyActionsContainer, submitModifyButton);
                            } else if (!anonymous_user::IsReadOnlyViewer(user.username())) {
                                // Show Modify Claim button
                                ui::Component modifyClaimButton = ComponentGenerator::createButton(
                                    "modifyClaimButton",
                                    "Modify Claim",
                                    "",
                                    "bg-blue-600",
                                    "hover:bg-blue-700",
                                    "text-white",
                                    "px-4 py-2",
                                    "rounded",
                                    "w-full transition-colors"
                                );
                                ComponentGenerator::addChild(modifyActionsContainer, modifyClaimButton);
                            }
                            break;
                        }
                    }
                    break;
                }
            }
            break;
        }
    }

    // Only add buttons if not in editing mode
    if (!editingDescription && !editingClaim && !anonymous_user::IsReadOnlyViewer(user.username())) {
        // Find descriptionActions container and add appropriate buttons
        for (int i = 0; i < mainLayout.children_size(); i++) {
            ui::Component* contentArea = mainLayout.mutable_children(i);
            if (contentArea->id() == "contentArea") {
                for (int j = 0; j < contentArea->children_size(); j++) {
                    ui::Component* centerContent = contentArea->mutable_children(j);
                    if (centerContent->id() == "centerContent") {
                        for (int k = 0; k < centerContent->children_size(); k++) {
                            ui::Component* descriptionBox = centerContent->mutable_children(k);
                            if (descriptionBox->id() == "descriptionBox") {
                                for (int l = 0; l < descriptionBox->children_size(); l++) {
                                    ui::Component* descriptionActions = descriptionBox->mutable_children(l);
                                    if (descriptionActions->id() == "descriptionActions") {
                                        // Add buttons based on ownership
                                        if (currentUserId == currentClaimCreatorId && modifyingCurrentClaim) {
                                            // User owns the claim and is in modify mode
                                            ui::Component editDescriptionButton = ComponentGenerator::createButton(
                                                "editDescriptionButton",
                                                "Edit Description",
                                                "",
                                                "bg-yellow-600",
                                                "hover:bg-yellow-700",
                                                "text-white",
                                                "px-4 py-2",
                                                "rounded",
                                                "transition-colors text-sm"
                                            );
                                            ComponentGenerator::addChild(descriptionActions, editDescriptionButton);

                                            ui::Component addChildClaim = ComponentGenerator::createButton(
                                                "addChildClaimButton",
                                                "Support",
                                                "",
                                                "bg-green-600",
                                                "hover:bg-green-700",
                                                "text-white",
                                                "px-4 py-2",
                                                "rounded",
                                                "transition-colors text-sm"
                                            );
                                            ComponentGenerator::addChild(descriptionActions, addChildClaim);
                                        } else if (currentUserId != currentClaimCreatorId) {
                                            // User does not own the claim
                                            if (challengingClaim) {
                                                // Currently challenging - show Cancel and Create Challenge buttons
                                                ui::Component cancelChallengeButton = ComponentGenerator::createButton(
                                                    "cancelChallengeButton",
                                                    "Cancel Challenge",
                                                    "",
                                                    "bg-gray-600",
                                                    "hover:bg-gray-700",
                                                    "text-white",
                                                    "px-4 py-2",
                                                    "rounded",
                                                    "transition-colors text-sm"
                                                );
                                                ComponentGenerator::addChild(descriptionActions, cancelChallengeButton);

                                                ui::Component openCreateChallengeButton = ComponentGenerator::createButton(
                                                    "openCreateChallengeButton",
                                                    "Create Challenge",
                                                    "",
                                                    "bg-green-600",
                                                    "hover:bg-green-700",
                                                    "text-white",
                                                    "px-4 py-2",
                                                    "rounded",
                                                    "transition-colors text-sm"
                                                );
                                                ComponentGenerator::addChild(descriptionActions, openCreateChallengeButton);
                                            } else {
                                                // Not challenging - show Challenge Claim button
                                                ui::Component challengeClaimButton = ComponentGenerator::createButton(
                                                    "challengeClaimButton",
                                                    "Challenge Claim",
                                                    "",
                                                    "bg-orange-600",
                                                    "hover:bg-orange-700",
                                                    "text-white",
                                                    "px-4 py-2",
                                                    "rounded",
                                                    "transition-colors text-sm"
                                                );
                                                ComponentGenerator::addChild(descriptionActions, challengeClaimButton);
                                            }
                                        }
                                        break;
                                    }
                                }
                                break;
                            }
                        }
                        break;
                    }
                }
                break;
            }
        }
    }

    // Add "Go to Challenged Claim" button if this is a challenge
    if (isChallenge) {
        for (int i = 0; i < mainLayout.children_size(); i++) {
            ui::Component* topSection = mainLayout.mutable_children(i);
            if (topSection->id() == "topSection") {
                for (int j = 0; j < topSection->children_size(); j++) {
                    ui::Component* leftTopSection = topSection->mutable_children(j);
                    if (leftTopSection->id() == "leftTopSection") {
                        // In challenge mode, replace default parent navigation with challenge-specific navigation.
                        leftTopSection->clear_children();
                        ui::Component seeOverviewButton = ComponentGenerator::createButton(
                            "seeOverviewButton",
                            "Back to Overview",
                            "",
                            "bg-emerald-500",
                            "hover:bg-emerald-600",
                            "text-white",
                            "px-4 py-2",
                            "rounded",
                            "transition-colors text-sm font-semibold ring-2 ring-emerald-300 shadow-lg"
                        );
                        ComponentGenerator::addChild(leftTopSection, seeOverviewButton);
                        ui::Component goToChallengedClaimButton = ComponentGenerator::createButton(
                            "goToChallengedClaimButton",
                            "Go To Challenged Claim",
                            "",
                            "bg-orange-600",
                            "hover:bg-orange-700",
                            "text-white",
                            "px-4 py-2",
                            "rounded",
                            "transition-colors text-sm"
                        );
                        ComponentGenerator::addChild(leftTopSection, goToChallengedClaimButton);
                        break;
                    }
                }
                break;
            }
        }
    }

    return mainLayout;
}
ui::Component FullDebatePageGenerator::AddAppropriateOverlays(const rendering_info::DebatePageRenderingInfo& info, const user::User& user, ui::Component mainLayout){
    user_engagement::DebatingInfo debatingInfo = user.engagement().debating_info();
    
    switch(debatingInfo.current_debate_action().action_type()) {
        case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_ADDING_CHILD_CLAIM: {
            // Modal overlay
            ui::Component modalOverlay = ComponentGenerator::createContainer(
                "addChildClaimModalOverlay",
                "fixed inset-0 flex items-center justify-center",
                "bg-black/50",
                "",
                "",
                "",
                "",
                "z-50"
            );

            // Modal content
            ui::Component modalContent = ComponentGenerator::createContainer(
                "addChildClaimModalContent",
                "",
                "bg-gray-800",
                "p-8",
                "",
                "border-2 border-gray-700",
                "rounded-lg",
                "w-full max-w-2xl"
            );

            // Modal title
            ui::Component modalTitle = ComponentGenerator::createText(
                "addChildClaimModalTitle",
                "Add Supporting Claim",
                "text-2xl",
                "text-white",
                "font-bold",
                "mb-6"
            );
            ComponentGenerator::addChild(&modalContent, modalTitle);

            // Claim sentence label
            ui::Component claimSentenceLabel = ComponentGenerator::createText(
                "claimSentenceLabel",
                "Claim Sentence:",
                "text-sm",
                "text-white",
                "font-semibold",
                "mb-2"
            );
            ComponentGenerator::addChild(&modalContent, claimSentenceLabel);

            // Claim sentence input
            ui::Component claimSentenceInput = ComponentGenerator::createMultiInput(
                "claimSentenceInput",
                "Enter the claim sentence...",
                "...and this too (optional)",
                "+ Add another claim",
                10,
                "descriptionInput",
                "Why this claim matters (optional)",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full"
            );
            ComponentGenerator::addChild(&modalContent, claimSentenceInput);

            ui::Component multiHint = ComponentGenerator::createText(
                "multiClaimHint",
                "Add more than one to say they support the claim together.",
                "text-xs",
                "text-gray-400",
                "",
                "mb-4 mt-1"
            );
            ComponentGenerator::addChild(&modalContent, multiHint);


            // Basis label
            ui::Component basisLabel = ComponentGenerator::createText(
                "linkTypeLabel",
                "How does this support the claim?",
                "text-sm",
                "text-white",
                "font-semibold",
                "mb-2"
            );
            ComponentGenerator::addChild(&modalContent, basisLabel);

            // Basis dropdown: whatever backend/config/bases.pbtxt lists, in its
            // order. Nothing here knows the names. Any claim can start a group
            // by taking a subdebate; under a group nothing else can go.
            ui::Component basisDropdown = ComponentGenerator::createDropdown(
                "linkTypeSelect",
                LinkKindsFor(info),
                info.current_claim_is_group() ? bases::GroupName() : bases::DefaultName(),
                "linkType",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-6"
            );
            ComponentGenerator::addChild(&modalContent, basisDropdown);

            // Voice: whose claim this is, if not the submitter's own. Blank
            // means "mine". The name becomes a user that holds the claim.
            ui::Component voiceLabel = ComponentGenerator::createText(
                "claimVoiceLabel",
                "Said by (leave blank if this is your own claim)",
                "text-sm",
                "text-white",
                "font-semibold",
                "mb-2"
            );
            ComponentGenerator::addChild(&modalContent, voiceLabel);
            ui::Component voiceInput = ComponentGenerator::createInput(
                "claimVoiceInput",
                "e.g. the reporter, Paul, AP",
                "claimVoice",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-6"
            );
            ComponentGenerator::addChild(&modalContent, voiceInput);

            // Source: where the claim was taken from, if anywhere. Not
            // evidence -- that is a child claim -- but the place to check.
            ui::Component sourceLabel = ComponentGenerator::createText(
                "claimSourceLabel",
                "Source (optional): where this was taken from",
                "text-sm",
                "text-white",
                "font-semibold",
                "mb-2"
            );
            ComponentGenerator::addChild(&modalContent, sourceLabel);
            ui::Component sourceUrlInput = ComponentGenerator::createInput(
                "claimSourceUrlInput",
                "Link",
                "claimSourceUrl",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-2"
            );
            ComponentGenerator::addChild(&modalContent, sourceUrlInput);
            ui::Component sourceImageInput = ComponentGenerator::createInput(
                "claimSourceImageInput",
                "Image link: a screenshot or chart of it (optional)",
                "claimSourceImage",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-2"
            );
            ComponentGenerator::addChild(&modalContent, sourceImageInput);
            ui::Component sourceExcerptInput = ComponentGenerator::createInput(
                "claimSourceExcerptInput",
                "The words on the page, as written",
                "claimSourceExcerpt",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-6"
            );
            ComponentGenerator::addChild(&modalContent, sourceExcerptInput);

            // Modal action buttons
            ui::Component modalActions = ComponentGenerator::createContainer(
                "modalActions",
                "flex gap-3 justify-end",
                "",
                "",
                "",
                "",
                "",
                ""
            );

            ui::Component cancelButton = ComponentGenerator::createButton(
                "closeAddChildClaimButton",
                "Cancel",
                "",
                "bg-gray-600",
                "hover:bg-gray-700",
                "text-white",
                "px-6 py-2",
                "rounded",
                "transition-colors"
            );
            ComponentGenerator::addChild(&modalActions, cancelButton);

            ui::Component submitButton = ComponentGenerator::createButton(
                "submitAddChildClaimButton",
                "Submit",
                "",
                "bg-blue-600",
                "hover:bg-blue-700",
                "text-white",
                "px-6 py-2",
                "rounded",
                "transition-colors"
            );
            ComponentGenerator::addChild(&modalActions, submitButton);

            ComponentGenerator::addChild(&modalContent, modalActions);
            ComponentGenerator::addChild(&modalOverlay, modalContent);
            ComponentGenerator::addChild(&mainLayout, modalOverlay);
            break;
        }
        case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_CHALLENGING_CLAIM: {
            // Modal overlay
            // check if its actually opened
            bool isChallengeModalOpen = debatingInfo.challenging_info().opened_challenge_modal();
            if (!isChallengeModalOpen) {
                break;
            }

            ui::Component addChallengeModalOverlay = ComponentGenerator::createContainer(
                "addChallengeModalOverlay",
                "fixed inset-0 flex items-center justify-center",
                "bg-black/50",
                "",
                "",
                "",
                "",
                "z-50"
            );

            // Modal content
            ui::Component addChallengeModalContent = ComponentGenerator::createContainer(
                "addChallengeModalContent",
                "",
                "bg-gray-800",
                "p-8",
                "",
                "border-2 border-gray-700",
                "rounded-lg",
                "w-full max-w-2xl"
            );

            // A link in the challenge list means the target is an argument.
            const bool challengingArgument = debatingInfo.challenging_info().link_ids_size() > 0;

            // Modal title
            ui::Component addChallengeModalTitle = ComponentGenerator::createText(
                "addChallengeModalTitle",
                "Challenge Sentence:",
                "text-2xl",
                "text-white",
                "font-bold",
                "mb-2"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, addChallengeModalTitle);

            // Instructions text
            ui::Component challengeInstructions = ComponentGenerator::createText(
                "challengeInstructions",
                challengingArgument
                    ? "Say why the evidence offered, even if true, does not prove the claim"
                    : "Should contradict or prove the statement you are challenging wrong or faulty",
                "text-sm",
                "text-gray-400",
                "",
                "mb-6"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeInstructions);

            // WHAT IS BEING CHALLENGED is whatever is selected -- a claim, or an
            // argument (a pill) -- and the modal says which, in one line. It used
            // to offer a list of the claim's arguments to pick from; that was
            // the only way to aim at an argument before pills were selectable,
            // and asking twice is worse than asking once.
            {
                std::string targetLine;
                if (challengingArgument) {
                    const int pickedLink = debatingInfo.challenging_info().link_ids(0);
                    std::string offered;
                    for (const auto& link : debatingInfo.links()) {
                        if (link.id() != pickedLink) {
                            continue;
                        }
                        for (const auto& c : info.children_claims()) {
                            if (c.id() == link.connect_to()) {
                                offered = c.sentence();
                            }
                        }
                    }
                    targetLine = "Challenging the argument for \"" + debatingInfo.current_claim().sentence() + "\"";
                    if (!offered.empty()) {
                        targetLine += ", offered: " + offered;
                    }
                } else {
                    targetLine = "Challenging: " + debatingInfo.current_claim().sentence();
                }
                ui::Component targetText = ComponentGenerator::createText(
                    "challengeTargetLine", targetLine, "text-sm",
                    challengingArgument ? "text-orange-300" : "text-gray-300", "", "mb-4");
                (*targetText.mutable_css())["overflow-wrap"] = "break-word";
                ComponentGenerator::addChild(&addChallengeModalContent, targetText);
            }

            // Challenge sentence input
            ui::Component challengeSentenceInput = ComponentGenerator::createMultiInput(
                "challengeSentenceInput",
                "Enter your challenge sentence...",
                "...and this too (optional)",
                "+ Add another claim",
                10,
                "challengeDescriptionInput",
                "Why this refutes it (optional)",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeSentenceInput);

            ui::Component challengeMultiHint = ComponentGenerator::createText(
                "challengeMultiClaimHint",
                "Add more than one to say they refute the claim together.",
                "text-xs",
                "text-gray-400",
                "",
                "mb-4 mt-1"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeMultiHint);

            // Basis label + dropdown.
            //
            // A challenge has a KIND too. "That is not what the word means"
            // (DEFINITIONAL) is a different move from "the evidence says
            // otherwise" (EVIDENTIAL), and only the basis records which.
            ui::Component challengeBasisLabel = ComponentGenerator::createText(
                "challengeLinkTypeLabel",
                "On what grounds?",
                "text-sm",
                "text-white",
                "font-semibold",
                "mb-2"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeBasisLabel);

            ui::Component challengeBasisDropdown = ComponentGenerator::createDropdown(
                "challengeLinkTypeSelect",
                LinkKindsFor(info),
                info.current_claim_is_group() ? bases::GroupName() : bases::DefaultName(),
                "challengeLinkType",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-6"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeBasisDropdown);

            // Voice: who is making this challenge, if not the submitter.
            ui::Component challengeVoiceLabel = ComponentGenerator::createText(
                "challengeVoiceLabel",
                "Said by (leave blank if this is your own challenge)",
                "text-sm",
                "text-white",
                "font-semibold",
                "mb-2"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeVoiceLabel);
            ui::Component challengeVoiceInput = ComponentGenerator::createInput(
                "challengeVoiceInput",
                "e.g. the reporter, Paul, AP",
                "challengeVoice",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-6"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeVoiceInput);

            ui::Component challengeSourceLabel = ComponentGenerator::createText(
                "challengeSourceLabel",
                "Source (optional): where this was taken from",
                "text-sm",
                "text-white",
                "font-semibold",
                "mb-2"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeSourceLabel);
            ui::Component challengeSourceUrlInput = ComponentGenerator::createInput(
                "challengeSourceUrlInput",
                "Link",
                "challengeSourceUrl",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-2"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeSourceUrlInput);
            ui::Component challengeSourceImageInput = ComponentGenerator::createInput(
                "challengeSourceImageInput",
                "Image link: a screenshot or chart of it (optional)",
                "challengeSourceImage",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-2"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeSourceImageInput);
            ui::Component challengeSourceExcerptInput = ComponentGenerator::createInput(
                "challengeSourceExcerptInput",
                "The words on the page, as written",
                "challengeSourceExcerpt",
                "bg-gray-700",
                "text-white",
                "border-gray-600",
                "p-3",
                "rounded",
                "w-full mb-6"
            );
            ComponentGenerator::addChild(&addChallengeModalContent, challengeSourceExcerptInput);

            // Modal action buttons
            ui::Component addChallengeModalActions = ComponentGenerator::createContainer(
                "addChallengeModalActions",
                "flex gap-3 justify-end",
                "",
                "",
                "",
                "",
                "",
                ""
            );

            ui::Component cancelChallengeModalButton = ComponentGenerator::createButton(
                "closeChallengeModalButton",
                "Cancel",
                "",
                "bg-gray-600",
                "hover:bg-gray-700",
                "text-white",
                "px-6 py-2",
                "rounded",
                "transition-colors"
            );
            ComponentGenerator::addChild(&addChallengeModalActions, cancelChallengeModalButton);

            ui::Component submitChallengeModalButton = ComponentGenerator::createButton(
                "submitChallengeModalButton",
                "Submit",
                "",
                "bg-blue-600",
                "hover:bg-blue-700",
                "text-white",
                "px-6 py-2",
                "rounded",
                "transition-colors"
            );
            ComponentGenerator::addChild(&addChallengeModalActions, submitChallengeModalButton);

            ComponentGenerator::addChild(&addChallengeModalContent, addChallengeModalActions);
            ComponentGenerator::addChild(&addChallengeModalOverlay, addChallengeModalContent);
            ComponentGenerator::addChild(&mainLayout, addChallengeModalOverlay);
            break;
        }
        case user_engagement::DebatingInfo_CurrentDebateAction_ActionType_CONNECTING_CLAIMS: {
            // TODO remove: was used for user manual linking claims (connect-claims modal disabled for now)
            break;
        }
        default:
            // No overlay needed
            break;
    }
    
    return mainLayout;
}

ui::Component FullDebatePageGenerator::GenerateMapSection(const rendering_info::FullDebateViewInfo& fullDebateInfo, int currentClaimId, float mapScale, VRUserDatabase* userDb, const std::string& selectedNodeOverride) {

    ui::Component mapSection = ComponentGenerator::createContainer(
        "mapSection",
        "w-full",
        "bg-gray-800",
        "p-6",
        "mt-6",
        "border-2 border-gray-700",
        "rounded",
        "min-h-[32rem]"
    );

    ui::Component mapTitle = ComponentGenerator::createText(
        "mapTitle",
        "Map",
        "text-2xl",
        "text-white",
        "font-semibold",
        "mb-4"
    );
    ComponentGenerator::addChild(&mapSection, mapTitle);

    ui::Component treeContainer = ComponentGenerator::createContainer(
        "mapTreeContainer",
        "w-full",
        "bg-gray-900/40",
        "p-4",
        "",
        "border border-gray-700",
        "rounded",
        ""
    );
    (*treeContainer.mutable_css())["overflow-x"] = "auto";
    (*treeContainer.mutable_css())["width"] = "100%";
    (*treeContainer.mutable_css())["max-width"] = "100%";
    // Use min-height so the container grows with deeper tree layers.
    // Base accounts for default canvas (200px card + 180px height + gaps + scale).
    (*treeContainer.mutable_css())["min-height"] = "580px";

    if (!fullDebateInfo.has_full_debate_tree() || fullDebateInfo.full_debate_tree().nodes_size() == 0) {
        ui::Component emptyText = ComponentGenerator::createText(
            "mapEmptyText",
            "No map data yet.",
            "text-sm",
            "text-gray-300",
            "",
            ""
        );
        ComponentGenerator::addChild(&treeContainer, emptyText);
        ComponentGenerator::addChild(&mapSection, treeContainer);
        return mapSection;
    }

    const rendering_info::FullDebateTree& tree = fullDebateInfo.full_debate_tree();
    std::unordered_map<int, const rendering_info::FullDebateTreeNode*> nodeById;
    std::vector<int> claimIds;
    claimIds.reserve(tree.nodes_size());
    for (int i = 0; i < tree.nodes_size(); ++i) {
        const rendering_info::FullDebateTreeNode& node = tree.nodes(i);
        nodeById[node.claim_id()] = &node;
        claimIds.push_back(node.claim_id());
    }
    std::sort(claimIds.begin(), claimIds.end());
    Log::debug(
        "[MapLayout] Start: nodes=" + std::to_string(tree.nodes_size()) +
        ", links=" + std::to_string(tree.links_size()) +
        ", proto_root_claim_id=" + std::to_string(tree.root_claim_id())
    );

    std::unordered_map<int, std::vector<int>> traversalChildrenById;
    std::unordered_set<int> hasIncoming;
    std::vector<std::pair<int, int>> challengeEdges;
    std::unordered_set<int> challengingClaimIds;
    std::unordered_set<int> challengedClaimIds;

    // Prefer explicit structural adjacency embedded on nodes.
    for (int i = 0; i < tree.nodes_size(); ++i) {
        const rendering_info::FullDebateTreeNode& node = tree.nodes(i);
        const int claimId = node.claim_id();

        for (int j = 0; j < node.child_claim_ids_size(); ++j) {
            const int childId = node.child_claim_ids(j);
            if (nodeById.count(childId) == 0) {
                continue;
            }
            traversalChildrenById[claimId].push_back(childId);
            hasIncoming.insert(childId);
            Log::debug(
                "[MapLayout] Node adjacency child edge: " +
                std::to_string(claimId) + " -> " + std::to_string(childId)
            );
        }

        for (int j = 0; j < node.parent_claim_ids_size(); ++j) {
            const int parentId = node.parent_claim_ids(j);
            if (nodeById.count(parentId) == 0) {
                continue;
            }
            traversalChildrenById[parentId].push_back(claimId);
            hasIncoming.insert(claimId);
            Log::debug(
                "[MapLayout] Node adjacency parent edge: " +
                std::to_string(parentId) + " -> " + std::to_string(claimId)
            );
        }
    }

    // Fallback: parent-child links from the link list if node-level adjacency is missing.
    for (int i = 0; i < tree.links_size(); ++i) {
        const rendering_info::FullDebateTreeLink& link = tree.links(i);
        if (nodeById.count(link.from_claim_id()) == 0 || nodeById.count(link.to_claim_id()) == 0) {
            continue;
        }

        if (link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE) {
            challengeEdges.push_back({link.from_claim_id(), link.to_claim_id()});
            challengingClaimIds.insert(link.from_claim_id());
            challengedClaimIds.insert(link.to_claim_id());
            traversalChildrenById[link.to_claim_id()].push_back(link.from_claim_id());
            Log::debug(
                "[MapLayout] Traversal challenge edge: " +
                std::to_string(link.to_claim_id()) + " -> " + std::to_string(link.from_claim_id()) +
                " (challenge link_id=" + std::to_string(link.link_id()) + ")"
            );
        }

        if (link.link_type() != rendering_info::FULL_DEBATE_TREE_PARENT_CHILD) {
            continue;
        }
        traversalChildrenById[link.from_claim_id()].push_back(link.to_claim_id());
        hasIncoming.insert(link.to_claim_id());
        Log::debug(
            "[MapLayout] Link fallback parent-child edge: " +
            std::to_string(link.from_claim_id()) + " -> " + std::to_string(link.to_claim_id()) +
            " (link_id=" + std::to_string(link.link_id()) + ")"
        );
    }

    for (auto& entry : traversalChildrenById) {
        std::vector<int>& children = entry.second;
        std::sort(children.begin(), children.end());
        children.erase(std::unique(children.begin(), children.end()), children.end());
        std::string childrenList;
        for (size_t i = 0; i < children.size(); ++i) {
            if (i > 0) {
                childrenList += ",";
            }
            childrenList += std::to_string(children[i]);
        }
        Log::debug(
            "[MapLayout] Traversal children parent=" + std::to_string(entry.first) +
            " -> [" + childrenList + "]"
        );
    }

    int rootClaimId = 0;
    if (tree.root_claim_id() != 0 && nodeById.count(tree.root_claim_id()) > 0) {
        rootClaimId = tree.root_claim_id();
        Log::debug("[MapLayout] Using proto root_claim_id=" + std::to_string(rootClaimId));
    } else {
        for (int claimId : claimIds) {
            if (hasIncoming.count(claimId) == 0) {
                rootClaimId = claimId;
                Log::debug("[MapLayout] Root selected by no-incoming rule=" + std::to_string(rootClaimId));
                break;
            }
        }
        if (rootClaimId == 0 && !claimIds.empty()) {
            rootClaimId = claimIds.front();
            Log::debug("[MapLayout] Root selected by fallback smallest id=" + std::to_string(rootClaimId));
        }
    }

    // Build one layered tree by assigning a single parent to each node in BFS order.
    // An ordered map: the support edges below are emitted by walking it, and
    // an unordered one would shuffle the graph's edge list between requests.
    std::map<int, std::vector<int>> treeChildren;
    std::unordered_set<int> visited;
    std::queue<int> q;

    if (rootClaimId != 0) {
        visited.insert(rootClaimId);
        q.push(rootClaimId);
    }

    while (!q.empty()) {
        const int current = q.front();
        q.pop();

        const auto childIt = traversalChildrenById.find(current);
        if (childIt == traversalChildrenById.end()) {
            continue;
        }

        for (int childId : childIt->second) {
            if (visited.count(childId) > 0) {
                Log::debug(
                    "[MapLayout] BFS skip already visited child=" + std::to_string(childId) +
                    " from parent=" + std::to_string(current)
                );
                continue;
            }
            visited.insert(childId);
            treeChildren[current].push_back(childId);
            q.push(childId);
            Log::debug(
                "[MapLayout] BFS assign parent: " +
                std::to_string(current) + " -> " + std::to_string(childId)
            );
        }
    }

    // Intentionally no disconnected fallback: map only shows claims reachable from root.

    for (auto& entry : treeChildren) {
        std::vector<int>& children = entry.second;
        std::sort(children.begin(), children.end());
        children.erase(std::unique(children.begin(), children.end()), children.end());
    }

    Log::debug(
        "[MapLayout] Tree ready for d3: root=" + std::to_string(rootClaimId) +
        ", nodes=" + std::to_string(claimIds.size()) +
        ", tree_edges=" + std::to_string(treeChildren.size()) +
        ", challenge_edges=" + std::to_string(challengeEdges.size())
    );

    // Build GRAPH component with nodes and edges
    ui::Component graphComp;
    graphComp.set_id("debateGraph");
    graphComp.set_type(ui::ComponentType::GRAPH);

    // Concession boxes: what someone said in giving way. Drawn as their own
    // kind, linked to the challenge by a CONCEDES pill.
    const std::set<int> concessionBoxes(fullDebateInfo.concession_claim_ids().begin(),
                                        fullDebateInfo.concession_claim_ids().end());
    const std::map<int, SubdebateTally> tallies = TallySubdebates(tree);

    // Add nodes
    for (int claimId : claimIds) {
        const rendering_info::FullDebateTreeNode* node = nodeById.at(claimId);
        auto* gNode = graphComp.add_nodes();
        gNode->set_id(std::to_string(claimId));
        gNode->set_text(node->sentence());
        switch (node->status()) {
            case debate::ClaimStatus::TRUE_CLAIM:    gNode->set_status("TRUE_CLAIM"); break;
            case debate::ClaimStatus::FALSE_CLAIM:   gNode->set_status("FALSE_CLAIM"); break;
            case debate::ClaimStatus::UNDETERMINED:  gNode->set_status("UNDETERMINED"); break;
            default:                                  gNode->set_status("UNDETERMINED"); break;
        }
        // The graph names WHOSE claim it is -- the voice when one was named --
        // since that is what the colour and initial on the node stand for.
        const int holderId = node->voice_id() > 0 ? node->voice_id() : node->creator_id();
        gNode->set_creator_id(holderId);
        if (userDb != nullptr) {
            // The name readers see (display name, else username).
            std::string creatorUsername = userDb->getDisplayName(holderId);
            gNode->set_creator_username(creatorUsername.empty() ? ("User " + std::to_string(holderId)) : creatorUsername);
        }
        gNode->set_is_root(claimId == rootClaimId);
        gNode->set_is_current(claimId == currentClaimId);
        // Challenge (root) claims -- those that challenge another claim -- get
        // an orange border in the map renderer.
        if (challengingClaimIds.count(claimId) > 0) {
            gNode->set_type("challenge");
        } else if (concessionBoxes.count(claimId) > 0) {
            gNode->set_type("concession");
        } else if (tallies.count(claimId) > 0) {
            gNode->set_type("group");
        }
    }

    // What each group shows in place of a status: a JSON object of claim id ->
    // its two lines. Both are digits and plain words, so nothing to escape.
    if (!tallies.empty()) {
        std::string json = "{";
        for (const auto& [claimId, tally] : tallies) {
            const auto lines = tally.lines();
            json += (json.size() > 1 ? "," : "") + ("\"" + std::to_string(claimId) + "\":[\"" + lines[0] +
                                                    "\",\"" + lines[1] + "\"]");
        }
        ComponentGenerator::addAttribute(&graphComp, "data-subdebates", json + "}");

        // How each subdebate is going, for its box and its card. One whose own
        // claim both camps hold says so instead of "Not challenged" or "Open".
        std::map<int, SubdebateScore> scores = ScoreSubdebates(fullDebateInfo);
        MarkAgreed(scores, FindAgreements(fullDebateInfo, [&](int id) {
            return userDb != nullptr && id > 0 ? userDb->getUsername(id) : std::string();
        }));
        json = "{";
        for (const auto& [claimId, score] : scores) {
            json += (json.size() > 1 ? "," : "") + ("\"" + std::to_string(claimId) + "\":" + score.json());
        }
        ComponentGenerator::addAttribute(&graphComp, "data-subdebate-scores", json + "}");
    }

    // A 1v1 match: the viewer's own moves not sent yet, drawn dashed. Only a
    // match sets any.
    if (fullDebateInfo.pending_claim_ids_size() > 0) {
        std::string json = "[";
        for (const int id : fullDebateInfo.pending_claim_ids()) {
            json += (json.size() > 1 ? ",\"" : "\"") + std::to_string(id) + "\"";
        }
        ComponentGenerator::addAttribute(&graphComp, "data-pending", json + "]");
    }

    // Claims given up by their author, for the node's "conceded" tag: a JSON
    // object of claim id -> who conceded it. One per claim; the first wins.
    {
        std::map<int, int> claimOfRelation;
        for (const auto& link : tree.links()) {
            if (link.link_type() == rendering_info::FULL_DEBATE_TREE_CHALLENGE) {
                claimOfRelation[link.link_id()] = link.to_claim_id();
            }
        }
        std::map<int, std::string> concededBy;
        for (int i = 0; i < fullDebateInfo.conceded_relation_ids_size() && i < fullDebateInfo.conceder_ids_size(); ++i) {
            auto it = claimOfRelation.find(fullDebateInfo.conceded_relation_ids(i));
            if (it == claimOfRelation.end() || nodeById.count(it->second) == 0 || concededBy.count(it->second)) continue;
            const std::string name = userDb != nullptr ? userDb->getDisplayName(fullDebateInfo.conceder_ids(i)) : "";
            concededBy[it->second] = name.empty() ? "its author" : name;
        }
        if (!concededBy.empty()) {
            std::string json = "{";
            for (const auto& [claimId, name] : concededBy) {
                std::string escaped;
                for (char ch : name) {
                    if (ch == '"' || ch == '\\') escaped += '\\';
                    if (static_cast<unsigned char>(ch) >= 0x20) escaped += ch;
                }
                json += (json.size() > 1 ? "," : "") + ("\"" + std::to_string(claimId) + "\":\"" + escaped + "\"");
            }
            ComponentGenerator::addAttribute(&graphComp, "data-conceded", json + "}");
        }
    }

    // The graph edges below are assembled from BFS adjacency, which has lost
    // which stored relation produced each one. Recover both the basis and the
    // relation id by keying the tree's link list on its endpoints -- the same
    // pair the adjacency uses.
    //
    // The relation id is what lets the renderer group several edges into one
    // junction. Endpoint keying is only sound while one pair of claims has at
    // most one relation between them, which holds today; a from-SET arriving
    // in the tree will need the id carried through adjacency instead.
    struct EdgeMeta {
        std::string basis;
        int relationId = 0;
        int targetRelationId = 0;  // an undercut ends at this relation's pill
    };
    std::map<std::pair<int, int>, EdgeMeta> metaByEndpoints;
    for (int i = 0; i < tree.links_size(); ++i) {
        const rendering_info::FullDebateTreeLink& link = tree.links(i);
        metaByEndpoints[{link.from_claim_id(), link.to_claim_id()}] =
            EdgeMeta{link.connection(), link.link_id(), link.to_relation_id()};
    }
    auto metaFor = [&](int from, int to) -> EdgeMeta {
        auto it = metaByEndpoints.find({from, to});
        return it == metaByEndpoints.end() ? EdgeMeta{} : it->second;
    };

    // Support edges, emitted in RELATION orientation: the supporting claim is
    // the source, what it supports is the target.
    //
    // That is the reverse of how the rows are stored (parent -> child) and the
    // reverse of how these edges used to be emitted. The old direction could
    // not express a hyperedge: several claims supporting one conclusion have to
    // SHARE A TARGET so they converge on a single junction, and in parent ->
    // child orientation sibling edges share a source and fan out instead.
    //
    // `treeChildren` is still parent -> children, so the ends are swapped here.
    //
    // CHALLENGE PAIRS ARE EXCLUDED. Challenges are deliberately pushed into the
    // traversal adjacency so the BFS can reach challenge claims -- otherwise a
    // challenge claim has no parent-child path from the root and would be
    // dropped from the layout entirely. But that adjacency is also what
    // treeChildren is built from, so without this filter every challenge is
    // emitted TWICE: once here as a support edge, and again below as the
    // challenge it actually is.
    //
    // The stored data was always correct -- LINKS holds only the CHALLENGE row.
    // The duplicate was invisible while an edge was just a line; junction nodes
    // made it show up as a phantom unlabelled "SUPPORTS" relation next to every
    // challenge.
    std::set<std::pair<int, int>> challengePairs;
    for (const auto& ce : challengeEdges) {
        challengePairs.insert({ce.first, ce.second});
    }

    // Edge ids come from the endpoints, not a running count: a count shifts
    // every later id when one edge is added, and the id is the edge's
    // identity on the client. One relation per pair of claims (see EdgeMeta).
    auto edgeId = [](int source, int target) {
        return "e" + std::to_string(source) + "_" + std::to_string(target);
    };
    for (const auto& entry : treeChildren) {
        for (int childId : entry.second) {
            // Same orientation as the challenge edges below: challenger first.
            if (challengePairs.count({childId, entry.first}) > 0) {
                continue;
            }
            auto* gEdge = graphComp.add_edges();
            gEdge->set_id(edgeId(childId, entry.first));
            gEdge->set_source(std::to_string(childId));      // the supporter
            gEdge->set_target(std::to_string(entry.first));  // the supported
            gEdge->set_type("SUPPORTS");
            // Metadata is still keyed by the STORED endpoints, which have not
            // moved -- only the direction we draw them in has.
            const EdgeMeta meta = metaFor(entry.first, childId);
            gEdge->set_basis(concessionBoxes.count(childId) > 0 ? "CONCEDES" : meta.basis);
            gEdge->set_relation_id(meta.relationId);
        }
    }

    // Add challenge edges, in the tree's link order (relation id).
    for (const auto& ce : challengeEdges) {
        auto* gEdge = graphComp.add_edges();
        gEdge->set_id(edgeId(ce.first, ce.second));
        gEdge->set_source(std::to_string(ce.first));
        gEdge->set_target(std::to_string(ce.second));
        gEdge->set_type("CHALLENGE");
        const EdgeMeta meta = metaFor(ce.first, ce.second);
        gEdge->set_basis(meta.basis);
        gEdge->set_relation_id(meta.relationId);
        if (meta.targetRelationId > 0) {
            gEdge->set_target_relation_id(meta.targetRelationId);
        }
    }

    // Highlight the selected argument pill if there is one, else the current claim.
    if (!selectedNodeOverride.empty()) {
        graphComp.set_selected_node_id(selectedNodeOverride);
    } else if (currentClaimId > 0) {
        graphComp.set_selected_node_id(std::to_string(currentClaimId));
    }

    ComponentGenerator::addChild(&treeContainer, graphComp);

    ComponentGenerator::addChild(&mapSection, treeContainer);

    return mapSection;
}

