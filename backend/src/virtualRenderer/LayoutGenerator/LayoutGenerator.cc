#include "PagePath.h"
#include "LayoutGenerator.h"

#include "moderator_to_vr.pb.h"
#include "layout.pb.h"
#include "rendering_info.pb.h"
#include "./pages/homePage/HomePageGenerator.h"
#include "./pages/homePage/HomePageInfoParser.h"
#include "./pages/debatePage/SingleStatementView/SingleDebatePageGenerator.h"
#include "./pages/debatePage/SingleStatementView/SingleDebatePageInfoParser.h"
#include "./pages/debatePage/FullDebateView/FullDebatePageGenerator.h"
#include "./pages/debatePage/FullDebateView/FullDebatePageInfoParser.h"
#include "./pages/debatePage/StepView/StepView.h"
#include "./pages/debatePage/BriefView/BriefView.h"
#include "./pages/debatePage/DuelView/DuelView.h"
#include "./pages/loginPage/LoginPageGenerator.h"
#include "./pages/errorPage/ErrorPageGenerator.h"
#include "./ComponentGenerator.h"
#include "../../utils/Log.h"
#include "../../utils/DemoMode.h"
#include "../../utils/AnonymousUser.h"
#include "../../utils/UsernamePolicy.h"
#include "../../utils/Spacing.h"

#include <cstdlib>
#include <string>

namespace {

// The bar across the top of every page. Left: the tool's name, which goes
// home. Right: "Sign in" for an anonymous visitor; a signed-in user's name
// and a small "Sign out". Built here, once, rather than by each page, so
// every page has the same one. It is the page's header region: the client
// gives it its height and surface (data-region="header").
ui::Component BuildSiteHeader(const user::User& user, const std::string& shownName) {
    ui::Component header = ComponentGenerator::createContainer("siteHeader", "w-full", "", "", "", "", "", "");
    ComponentGenerator::addAttribute(&header, "data-region", "header");
    auto& headerCss = *header.mutable_css();
    headerCss["display"] = "flex";
    headerCss["flex-direction"] = "row";
    headerCss["justify-content"] = "space-between";
    headerCss["align-items"] = "center";
    headerCss["gap"] = spacing::Step(3);

    // Left: the name, then the home tabs (Hub | Explore | About).
    // On the home page the current tab is lit the way the Debate | Brief
    // tabs are; inside a debate none is.
    ui::Component left = ComponentGenerator::createContainer("siteHeaderNav", "", "", "", "", "", "", "");
    (*left.mutable_css())["display"] = "flex";
    (*left.mutable_css())["flex-direction"] = "row";
    (*left.mutable_css())["align-items"] = "center";
    (*left.mutable_css())["flex-wrap"] = "wrap";
    (*left.mutable_css())["gap"] = spacing::Step(1);
    // It may narrow to the screen; the client lets it scroll sideways (index.css).
    (*left.mutable_css())["flex"] = "1 1 auto";
    (*left.mutable_css())["min-width"] = "0";

    ui::Component home = ComponentGenerator::createButton(
        "goHomeButton", "DebateTool", "", "bg-transparent", "", "", "", "", "");
    (*home.mutable_css())["background"] = "transparent";
    (*home.mutable_css())["border"] = "none";
    (*home.mutable_css())["padding"] = "0";
    (*home.mutable_css())["color"] = "var(--text)";
    (*home.mutable_css())["font-size"] = "15px";
    (*home.mutable_css())["font-weight"] = "650";
    (*home.mutable_css())["margin-right"] = spacing::Step(3);
    ComponentGenerator::addChild(&left, home);

    const bool visitor = anonymous_user::IsAnonymousUsername(user.username());
    // A profile and the New debate page are drawn on the home page but are
    // none of its tabs.
    const bool onHome = user.engagement().current_action() == user_engagement::ACTION_HOME &&
                        user.engagement().home_view().profile_user_id() == 0 &&
                        (visitor || !user.engagement().home_view().create_open());
    const std::string active =
        onHome ? HomePageGenerator::ActiveTab(user.engagement().home_view(), visitor) : std::string();
    auto tab = [&](const std::string& id, const std::string& label, bool lit) {
        ComponentGenerator::addChild(&left, StepView::BuildTab(id, label, lit));
    };
    tab("homeTab_home", "Hub", active == "home");
    tab("homeTab_explore", "Explore", active == "explore");
    tab("homeTab_about", "About", active == "about");
    ComponentGenerator::addChild(&header, left);

    ui::Component account = ComponentGenerator::createContainer("siteHeaderAccount", "", "", "", "", "", "", "");
    (*account.mutable_css())["display"] = "flex";
    (*account.mutable_css())["flex-direction"] = "row";
    (*account.mutable_css())["align-items"] = "center";
    (*account.mutable_css())["gap"] = spacing::Step(3);
    // The colour theme: the page shows the next one and switches to it
    // (ButtonComponent), then tells the server (setTheme_<name>).
    ui::Component theme = ComponentGenerator::createButton("themeToggle", "", "", "bg-transparent", "", "", "", "", "text-sm");
    (*theme.mutable_css())["background"] = "transparent";
    (*theme.mutable_css())["border"] = "none";
    (*theme.mutable_css())["padding"] = spacing::Pad(0, 1);
    (*theme.mutable_css())["color"] = "var(--text-2)";
    ComponentGenerator::addChild(&account, theme);
    if (anonymous_user::IsAnonymousUsername(user.username())) {
        // Outlined, small: the one filled button on a screen is the page's own.
        ComponentGenerator::addChild(&account, ComponentGenerator::createButton(
            "openSignInButton", "Sign in", "", "bg-gray-700", "", "", "", "", "text-sm"));
    } else {
        // Your avatar and name open a menu (ContainerComponent data-menu):
        // your profile, its Settings tab, and Sign out.
        const std::string id = std::to_string(user.user_id());
        ui::Component menu = ComponentGenerator::createContainer("accountMenu", "own-style account-menu", "", "", "", "", "", "");
        // The name you show (display name, else your handle); the frontend
        // draws its first letter as the avatar.
        ComponentGenerator::addAttribute(&menu, "data-menu", shownName.empty() ? user.username() : shownName);
        ComponentGenerator::addAttribute(&menu, "data-menu-tone", std::to_string(user.user_id() % 8));
        ComponentGenerator::addChild(&menu, ComponentGenerator::createButton(
            "openProfile_menu_" + id, "My profile", "", "bg-transparent", "", "", "", "", "menu-item"));
        ComponentGenerator::addChild(&menu, ComponentGenerator::createButton(
            "menuSettings", "Settings", "", "bg-transparent", "", "", "", "", "menu-item"));
        ComponentGenerator::addChild(&menu, ComponentGenerator::createButton(
            "openFeedback_menu", "Send feedback", "", "bg-transparent", "", "", "", "", "menu-item"));
        // An auto-login build has no session to leave.
        if (!demo_mode::autoLogin) {
            ComponentGenerator::addChild(&menu, ComponentGenerator::createButton(
                "logoutButton", "Sign out", "logout", "bg-transparent", "", "", "", "", "menu-item"));
        }
        ComponentGenerator::addChild(&account, menu);
    }
    ComponentGenerator::addChild(&header, account);
    return header;
}

// The sign-in form in a modal over whatever page the visitor is on. Its
// title says why it opened: what the visitor pressed (remembered on their
// record, replayed once they sign in), or plain "Sign in" from the header.
ui::Component BuildSignInModal(const user::User& user, const std::string& error,
                               const std::string& prefillUsername) {
    ui::Component overlay = ComponentGenerator::createContainer(
        "signInModalOverlay", "fixed inset-0 flex items-center justify-center", "bg-black/50",
        "", "", "", "", "z-50");
    // Above the docked chat (40) and any page dialog (50).
    (*overlay.mutable_css())["z-index"] = "60";

    ui::Component content = ComponentGenerator::createContainer(
        "signInModalContent", "flex flex-col items-stretch gap-3", "bg-gray-800", "p-8", "",
        "border-2 border-gray-700", "rounded-lg", "w-full max-w-md");

    ComponentGenerator::addChild(&content, ComponentGenerator::createText(
        "signInModalTitle", anonymous_user::SignInTitle(user.pending_action()), "text-xl",
        "text-white", "font-semibold", ""));
    ComponentGenerator::addChild(&content, ComponentGenerator::createText(
        "signInModalDescription",
        "Use a username and password (a new name makes an account), or Google. You will come back to this page.",
        "text-sm", "text-gray-400", "", ""));
    if (!error.empty()) {
        ComponentGenerator::addChild(&content, ComponentGenerator::createText(
            "loginError", error, "text-sm", "text-red-400", "font-medium", ""));
    }

    LoginPageGenerator::AddLoginForm(&content, prefillUsername);

    ComponentGenerator::addChild(&content, ComponentGenerator::createButton(
        "closeSignInButton", "Not now", "", "bg-transparent", "", "", "", "", "text-xs self-end"));

    ComponentGenerator::addChild(&overlay, content);
    return overlay;
}

// The feedback form, in a modal over whatever page the reader is on (like
// the sign-in modal). One box for what's wrong or missing, an optional
// email for a reply, Send. Once sent: a thank-you in its place.
ui::Component BuildFeedbackModal(const user::User& user) {
    ui::Component overlay = ComponentGenerator::createContainer(
        "feedbackModalOverlay", "fixed inset-0 flex items-center justify-center", "bg-black/50",
        "", "", "", "", "z-50");
    (*overlay.mutable_css())["z-index"] = "60";
    (*overlay.mutable_css())["padding"] = spacing::Step(3);

    ui::Component content = ComponentGenerator::createContainer(
        "feedbackModalContent", "flex flex-col items-stretch gap-3", "bg-gray-800", "p-8", "",
        "border-2 border-gray-700", "rounded-lg", "w-full max-w-md");
    ComponentGenerator::addChild(&content, ComponentGenerator::createText(
        "feedbackModalTitle", "Send feedback", "text-xl", "text-white", "font-semibold", ""));

    const std::string& notice = user.feedback_notice();
    if (notice == "sent") {
        ComponentGenerator::addChild(&content, ComponentGenerator::createText(
            "feedbackThanks", "Thanks! It was sent, and it helps make DebateTool better.",
            "text-sm", "text-gray-300", "", ""));
        ui::Component row = ComponentGenerator::createContainer("feedbackButtons", "", "", "", "", "", "", "");
        (*row.mutable_css())["display"] = "flex";
        (*row.mutable_css())["flex-direction"] = "row";
        (*row.mutable_css())["justify-content"] = "flex-end";
        ComponentGenerator::addChild(&row, ComponentGenerator::createButton(
            "feedbackCloseButton", "Close", "", "bg-gray-700", "", "", "", "", "text-sm"));
        ComponentGenerator::addChild(&content, row);
        ComponentGenerator::addChild(&overlay, content);
        return overlay;
    }

    ComponentGenerator::addChild(&content, ComponentGenerator::createText(
        "feedbackModalDescription",
        "What's confusing, broken, or missing? It goes straight to the person who runs DebateTool.",
        "text-sm", "text-gray-400", "", ""));
    if (!notice.empty()) {
        ComponentGenerator::addChild(&content, ComponentGenerator::createText(
            "feedbackError", notice, "text-sm", "text-red-400", "font-medium", ""));
    }
    ui::Component box = ComponentGenerator::createTextarea(
        "feedbackText", "What's confusing, broken, or missing?", "feedback", 5);
    ComponentGenerator::addAttribute(&box, "maxLength", "2000");
    if (!user.feedback_draft().empty()) ComponentGenerator::addAttribute(&box, "data-value", user.feedback_draft());
    ComponentGenerator::addChild(&content, box);
    ui::Component email = ComponentGenerator::createInput(
        "feedbackEmail", "Email, if you'd like a reply (optional)", "email", "bg-gray-800", "text-white",
        "border-gray-600", "p-3", "rounded", "w-full", user.feedback_email_draft());
    ComponentGenerator::addAttribute(&email, "maxLength", "200");
    ComponentGenerator::addChild(&content, email);
    ComponentGenerator::addChild(&content, ComponentGenerator::createText(
        "feedbackNote",
        "Sent with the page you're on, your handle if you're signed in, your theme and window width. "
        "No IP address. Only the admin sees it.",
        "text-xs", "text-gray-500", "", ""));

    ui::Component buttons = ComponentGenerator::createContainer("feedbackButtons", "", "", "", "", "", "", "");
    (*buttons.mutable_css())["display"] = "flex";
    (*buttons.mutable_css())["flex-direction"] = "row";
    (*buttons.mutable_css())["justify-content"] = "flex-end";
    (*buttons.mutable_css())["gap"] = spacing::Step(2);
    ComponentGenerator::addChild(&buttons, ComponentGenerator::createButton(
        "feedbackCloseButton", "Not now", "", "bg-transparent", "", "", "", "", "text-sm"));
    ComponentGenerator::addChild(&buttons, ComponentGenerator::createButton(
        "feedbackSendButton", "Send", "", "bg-blue-600", "", "", "", "", "text-sm"));
    ComponentGenerator::addChild(&content, buttons);
    ComponentGenerator::addChild(&overlay, content);
    return overlay;
}

// Every page's header goes first in its root container; the sign-in modal,
// when it is open, goes last so it draws over everything else. A debate
// page's Debate | Brief tabs (its top bar) move up into the header, after
// the home tabs and a "/", so the page below is all argument.
void AddHeaderAndSignIn(ui::Page& page, const user::User& user, const std::string& signInError,
                        const std::string& signInUsername, const std::string& shownName) {
    if (page.components_size() == 0) {
        return;
    }
    ui::Component* root = page.mutable_components(0);
    ui::Component header = BuildSiteHeader(user, shownName);
    for (int i = 0; i < root->children_size(); ++i) {
        const std::string& id = root->children(i).id();
        if (id != "stepViewTopBar" && id != "briefTopBar") continue;
        for (auto& nav : *header.mutable_children()) {
            if (nav.id() != "siteHeaderNav") continue;
            ui::Component sep = ComponentGenerator::createText("siteHeaderSep", "/", "", "", "", "");
            (*sep.mutable_css())["color"] = "var(--text-3)";
            (*sep.mutable_css())["margin"] = "0 6px";  // the top bar stays as it is: not on the scale
            ComponentGenerator::addChild(&nav, sep);
            for (const auto& child : root->children(i).children()) {
                ComponentGenerator::addChild(&nav, child);
            }
        }
        root->mutable_children()->DeleteSubrange(i, 1);
        break;
    }
    // Each word in the header keeps its width, and the tabs scroll sideways
    // instead (index.css): a squeezed button clips its text, which on a phone
    // cut "Debate Hub" to "bate H".
    for (auto& part : *header.mutable_children()) {
        if (part.id() != "siteHeaderNav" && part.id() != "siteHeaderAccount") continue;
        for (auto& item : *part.mutable_children()) {
            (*item.mutable_css())["flex-shrink"] = "0";
            (*item.mutable_css())["white-space"] = "nowrap";
        }
    }
    *root->add_children() = header;
    for (int i = root->children_size() - 1; i > 0; --i) {
        root->mutable_children()->SwapElements(i, i - 1);
    }
    if (anonymous_user::IsAnonymousUsername(user.username()) &&
        (user.sign_in_open() || !signInError.empty())) {
        *root->add_children() = BuildSignInModal(user, signInError, signInUsername);
    }
    if (user.feedback_open()) {
        *root->add_children() = BuildFeedbackModal(user);
    }
}

ui::Page GeneratePage(const moderator_to_vr::ModeratorToVRMessage& info, VRUserDatabase& userDb);

// A closed account is "deleted-<id>" inside; on a page it is "Deleted
// account", wherever its name was going to appear -- a claim's author, a
// list of who agreed, a card's "whose move", a graph node. Done here, once,
// over everything a page shows (never its ids, which the client sends back),
// rather than at each of the many places a name is looked up.
void ScrubDeletedNames(ui::Component* c) {
    if (c->text().find(username_policy::kDeletedPrefix) != std::string::npos) {
        c->set_text(username_policy::ScrubDeletedNames(c->text()));
    }
    for (auto& attribute : *c->mutable_attributes()) {
        if (attribute.second.find(username_policy::kDeletedPrefix) != std::string::npos) {
            attribute.second = username_policy::ScrubDeletedNames(attribute.second);
        }
    }
    for (auto& node : *c->mutable_nodes()) {
        node.set_text(username_policy::ScrubDeletedNames(node.text()));
        node.set_creator_username(username_policy::ScrubDeletedNames(node.creator_username()));
    }
    for (auto& child : *c->mutable_children()) {
        ScrubDeletedNames(&child);
    }
}

// Every plain container's gap, said by the server. The client lays a plain
// container out as a column and adds no gap of its own (ContainerComponent);
// one that names no gap gets the scale's group step here, the 12px the
// client used to add unasked. The rule for "plain" is the client's: no
// flex or grid class, not the stylesheet's (own-style), and none of the
// attributes that give a container a layout of its own.
bool hasToken(const std::string& classes, const std::string& token) {
    size_t at = 0;
    while ((at = classes.find(token, at)) != std::string::npos) {
        const bool startOk = at == 0 || classes[at - 1] == ' ';
        const bool endOk = at + token.size() == classes.size() || classes[at + token.size()] == ' ';
        if (startOk && endOk) return true;
        at += token.size();
    }
    return false;
}

void DefaultGaps(ui::Component* c) {
    if (c->type() == ui::ComponentType::CONTAINER) {
        const std::string& classes = c->style().custom_class();
        const auto& attributes = c->attributes();
        bool plain = classes.find("flex") == std::string::npos && classes.find("grid") == std::string::npos &&
                     !hasToken(classes, "own-style");
        for (const char* key : {"data-layout", "data-view", "data-section", "data-region", "data-fold"}) {
            if (attributes.count(key)) plain = false;
        }
        for (const auto& child : c->children()) {
            if (child.attributes().count("data-region")) plain = false;
        }
        if (plain && !c->css().count("gap")) (*c->mutable_css())["gap"] = spacing::Step(3);
    }
    for (auto& child : *c->mutable_children()) DefaultGaps(&child);
}

}  // namespace

ui::Page LayoutGenerator::generateLayout(const moderator_to_vr::ModeratorToVRMessage& info, VRUserDatabase& userDb,
                                         const std::string& signInError, const std::string& signInUsername) {
    ui::Page page = GeneratePage(info, userDb);
    // Every page sets a developer's title bar ("Debate Topic Entry | commit:
    // ..."). It is shown only with DEBATE_DEV_CHROME=1 on the server; the
    // commit is in the home page's footer instead.
    const char* devChrome = std::getenv("DEBATE_DEV_CHROME");
    if (devChrome == nullptr || std::string(devChrome) != "1") {
        page.clear_title();
    }
    if (page.page_id() == "home" || page.page_id() == "debate") {
        AddHeaderAndSignIn(page, info.user(), signInError, signInUsername, userDb.getDisplayName(info.user().user_id()));
    }
    // Where this page lives, so the address bar can be copied as a link.
    page.set_url_path(PagePath(page.page_id(), info.user().engagement().debating_info().debate_id(),
                               info.user().current_scope().full_debate().focus_claim_id()));
    // The about tab has an address of its own.
    const user_engagement::HomeView& homeView = info.user().engagement().home_view();
    if (page.url_path() == "/" && homeView.profile_user_id() == 0 && !homeView.create_open() &&
        HomePageGenerator::ActiveTab(homeView, false) == "about") {
        page.set_url_path("/about");
    }
    // A person's profile: "/user/@<handle>", or "/person/<id>" (PagePath.h).
    if (page.url_path() == "/" && homeView.profile_user_id() > 0 && !homeView.create_open()) {
        const auto& p = info.profile();
        page.set_url_path(p.user_id() == homeView.profile_user_id()
                              ? ProfilePath(p.user_id(), p.username(), p.kind())
                              : "/person/" + std::to_string(homeView.profile_user_id()));
    }
    // So is the New debate page (HomePageGenerator draws it while
    // create_open; a visitor never gets it).
    if (page.url_path() == "/" && homeView.create_open() &&
        !anonymous_user::IsAnonymousUsername(info.user().username())) {
        page.set_url_path("/new");
    }
    // The reader's colours, so they follow them from browser to browser.
    page.set_theme(info.user().theme());
    for (auto& component : *page.mutable_components()) {
        ScrubDeletedNames(&component);
        DefaultGaps(&component);
    }
    return page;
}

namespace {
ui::Page GenerateDebatePage(const moderator_to_vr::ModeratorToVRMessage& info, VRUserDatabase& userDb);

ui::Page GeneratePage(const moderator_to_vr::ModeratorToVRMessage& info, VRUserDatabase& userDb) {
    // ok so we need to decode the info and generate a page based on it
    // so we should check user engagement first
    const auto action = info.user().engagement().current_action();
    Log::debug("[LayoutGenerator] Collection - " + std::to_string(info.collection().claims_by_id_size()) + " claims, " + std::to_string(info.collection().links_by_id_size()) + " links");
    if (action == user_engagement::ACTION_HOME) {
        // generate home page
        Log::info("[LayoutGenerator] Generating Home Page");
        rendering_info::HomePageRenderingInfo homePageInfo = HomePageInfoParser::ParseFromResponse(info);
        return HomePageGenerator::GenerateHomePage(homePageInfo);
    }

    if (action == user_engagement::ACTION_DEBATING) {
        // A 1v1 match is the ordinary page with the match added on top.
        ui::Page page = GenerateDebatePage(info, userDb);
        if (info.has_duel()) DuelView::AddMatchLayer(&page, info.duel(), info.collection(), info.user());
        return page;
    }

    Log::info("[LayoutGenerator] Unknown engagement action, generating error not found page with a go home button.");
    Log::info("[LayoutGenerator] engagement action: " + std::to_string(action));
    return ErrorPageGenerator::GenerateErrorPage();
}

ui::Page GenerateDebatePage(const moderator_to_vr::ModeratorToVRMessage& info, VRUserDatabase& userDb) {
    {
        // generate debate page
        Log::info("[LayoutGenerator] Generating Debate Page");
        debate::ScopeType scopeType = info.user().current_scope().scopetype();
        if (scopeType == debate::SINGLE_CLAIM) {
            Log::info("[LayoutGenerator] Generating Single Claim Debate Page");
            rendering_info::DebatePageRenderingInfo debatePageInfo = DebatePageInfoParser::ParseFromUser(info.user(), info.collection());
            return DebatePageGenerator::GenerateSingleDebatePage(debatePageInfo, info.user());
        } else if (scopeType == debate::FULL_DEBATE) {
            Log::info("[LayoutGenerator] Generating Full Debate Page");
            rendering_info::FullDebateViewInfo fullDebateInfo = FullDebatePageInfoParser::ParseFullDebateViewInfo(info.collection(), info.user().user_id(), info.user().username(), info.user().engagement().debating_info().current_claim().id());
            for (int id : info.user().engagement().debating_info().viewer_locked_claim_ids()) {
                fullDebateInfo.add_viewer_locked_claim_ids(id);
            }
            for (int id : info.user().engagement().debating_info().viewer_held_claim_ids()) {
                fullDebateInfo.add_viewer_held_claim_ids(id);
            }
            *fullDebateInfo.mutable_conceded_relation_ids() = info.user().engagement().debating_info().conceded_relation_ids();
            *fullDebateInfo.mutable_conceder_ids() = info.user().engagement().debating_info().conceder_ids();
            *fullDebateInfo.mutable_concession_claim_ids() = info.user().engagement().debating_info().concession_claim_ids();
            *fullDebateInfo.mutable_vote_claim_ids() = info.user().engagement().debating_info().vote_claim_ids();
            *fullDebateInfo.mutable_vote_agree() = info.user().engagement().debating_info().vote_agree();
            *fullDebateInfo.mutable_vote_disagree() = info.user().engagement().debating_info().vote_disagree();
            *fullDebateInfo.mutable_viewer_rejected_claim_ids() = info.user().engagement().debating_info().viewer_rejected_claim_ids();
            if (info.has_duel()) DuelView::MarkMatch(info.duel(), info.user(), &fullDebateInfo);
            if (info.user().current_scope().has_full_debate() &&
                info.user().current_scope().full_debate().top_view()) {
                if (info.user().current_scope().full_debate().brief_view()) {
                    Log::info("[LayoutGenerator] brief_view=true, generating Brief page");
                    return BriefView::GenerateBriefPage(fullDebateInfo, info.collection(), userDb, info.user());
                }
                Log::info("[LayoutGenerator] top_view=true, generating Step View page");
                return StepView::GenerateStepViewPage(fullDebateInfo, info.collection(), userDb, info.user());
            }
            rendering_info::DebatePageRenderingInfo debatePageInfo = FullDebatePageInfoParser::ParseFromUser(info.user(), info.collection());
            return FullDebatePageGenerator::GenerateFullDebatePage(debatePageInfo, fullDebateInfo, info.user());
        }
        else {
            Log::warn("[LayoutGenerator] Unknown scope type, defaulting to generating Single Claim Debate Page");
            rendering_info::DebatePageRenderingInfo debatePageInfo = DebatePageInfoParser::ParseFromUser(info.user(), info.collection());
            return DebatePageGenerator::GenerateSingleDebatePage(debatePageInfo, info.user());
        }
    }
}
}  // namespace

