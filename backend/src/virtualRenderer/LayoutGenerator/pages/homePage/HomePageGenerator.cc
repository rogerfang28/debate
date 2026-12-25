#include "../../../../utils/Spacing.h"
#include "HomePageGenerator.h"
#include "../../PagePath.h"
#include "../../../LayoutGenerator/ComponentGenerator.h"
#include "../../../../utils/DemoMode.h"
#include "../../../../utils/AnonymousUser.h"
#include "../../../../utils/AiAvailability.h"
#include "../../../../utils/TutorialLibrary.h"
#include "../../../../utils/Duel.h"
#include "../../../../utils/SiteSwitches.h"
#include "../../../../utils/UsernamePolicy.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <utility>
#include <vector>

// The home page has three tabs, picked in the header (LayoutGenerator) and
// remembered on the reader's engagement.home_view:
//
//   Hub      ("/") where every reader lands. Signed in: what is waiting on
//            them, their debates, featured debates. A guest: the featured
//            debate, the others, and how to start one.
//   Explore  every debate as a one-line row, with a search, filters and
//            a sort.
//   About    ("/about") what the site is, shown with the featured debate's
//            own first step challenge, in its people's words.
//
// Everything shown comes from the per-debate cards the moderator caches
// (HomePageResponseGenerator): nothing here reads a debate.

namespace {

using Topic = rendering_info::HomeDebateTopicRenderInfo;
using Rules = std::vector<std::pair<std::string, std::string>>;

void css(ui::Component* component, const Rules& rules) {
    for (const auto& rule : rules) {
        (*component->mutable_css())[rule.first] = rule.second;
    }
}

ui::Component text(const std::string& id, const std::string& words, const Rules& rules) {
    ui::Component component = ComponentGenerator::createText(id, words, "", "", "", "");
    css(&component, rules);
    return component;
}

ui::Component box(const std::string& id, const Rules& rules) {
    ui::Component component = ComponentGenerator::createContainer(id, "w-full", "", "", "", "", "", "");
    css(&component, rules);
    return component;
}

const Rules kColumn = {{"display", "flex"}, {"flex-direction", "column"}, {"gap", "0"}};
// The theme's tokens (index.css): captions, muted words, and the two
// status colours -- red while someone owes a reply, green when settled.
const Rules kCaption = {
    {"color", "var(--text-3)"}, {"font-size", "12px"}, {"font-weight", "600"}, {"margin", "0"},
    {"letter-spacing", "0.06em"}, {"text-transform", "uppercase"},
};
const Rules kMuted = {
    {"color", "var(--text-3)"}, {"font-size", "13px"}, {"font-weight", "400"}, {"line-height", "1.5"}, {"margin", "0"},
};
// The home page's opening line. Wording waits on Roger (proposed 2026-12-20).
const char* kSiteIntro =
    "See a public argument laid out as claims, challenges and replies, each backed by the speaker's own words. "
    "It doesn't pick a winner.";
const char* kOpenColor = "var(--open)";
const char* kSettledColor = "var(--settled)";
const char* kMiddot = "  \xC2\xB7  ";

// Cut to at most maxBytes without splitting a UTF-8 character (a string
// field must stay valid UTF-8), at a word break when there is one nearby.
std::string truncate(const std::string& s, size_t maxBytes) {
    if (s.size() <= maxBytes) return s;
    size_t cut = maxBytes;
    while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) --cut;
    const size_t space = s.rfind(' ', cut);
    if (space != std::string::npos && space + 24 > cut) cut = space;
    return s.substr(0, cut) + "...";
}

std::string count(int n, const std::string& one, const std::string& many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

// "just now", "5m ago", "3h ago", "2d ago", "4mo ago", "1y ago".
std::string ago(long long at, long long now) {
    if (at <= 0) return "";
    const long long s = std::max<long long>(0, now - at);
    if (s < 60) return "just now";
    if (s < 3600) return std::to_string(s / 60) + "m ago";
    if (s < 86400) return std::to_string(s / 3600) + "h ago";
    if (s < 86400LL * 30) return std::to_string(s / 86400) + "d ago";
    if (s < 86400LL * 365) return std::to_string(s / (86400LL * 30)) + "mo ago";
    return std::to_string(s / (86400LL * 365)) + "y ago";
}

std::string titleOf(const Topic& t) {
    return t.root_text().empty() ? t.topic() : t.root_text();
}

// The debate's own name, when it has one apart from its main claim; else "".
std::string nameOf(const Topic& t) {
    return !t.root_text().empty() && !t.topic().empty() && t.topic() != t.root_text() ? t.topic() : std::string();
}

std::string idOf(const Topic& t) {
    return std::to_string(t.debate_root_claim_id());
}

bool isOpen(const Topic& t) {
    return t.open_challenge_count() > 0 || t.owing_size() > 0;
}

// Whose move it is: the party owing the most replies.
std::string turnOf(const Topic& t) {
    if (t.owing_size() == 0) return "Settled";
    return t.owing(0).who() + "'s move";
}

// A small round status dot: red while a challenge is open, green otherwise.
ui::Component dot(const std::string& id, bool open) {
    ui::Component d = ComponentGenerator::createContainer(id, "", "", "", "", "", "", "");
    css(&d, {{"width", "8px"}, {"height", "8px"}, {"min-width", "8px"},
             {"border-radius", "9999px"}, {"background", open ? kOpenColor : kSettledColor},
             {"flex", "0 0 auto"}, {"display", "block"}, {"gap", "0"}});
    return d;
}

// A quiet text-style button: a link that is a server press.
ui::Component linkButton(const std::string& id, const std::string& label) {
    ui::Component b = ComponentGenerator::createButton(id, label, "", "", "", "", "", "", "text-sm");
    css(&b, {{"background", "transparent"}, {"border", "none"}, {"color", "var(--accent)"},
             {"cursor", "pointer"}, {"align-self", "flex-start"}, {"padding", "0"},
             {"font-size", "13px"}, {"font-weight", "400"}});
    return b;
}

// A pill: a filter or a sort choice; the lit one is the current choice.
ui::Component pill(const std::string& id, const std::string& label, bool active) {
    ui::Component b = ComponentGenerator::createButton(id, label, "", "", "", "", "", "", "text-xs rounded-full");
    css(&b, {{"background", active ? "var(--accent-soft)" : "transparent"},
             {"border", active ? "1px solid transparent" : "1px solid var(--line)"},
             {"color", active ? "var(--accent-hover)" : "var(--text-2)"}, {"cursor", "pointer"}});
    return b;
}

// One debate as one line: dot, title (and, when asked, a meta line and the
// claims that matched a search), whose move it is on the right. The whole
// row is one press (data-click), opening the debate on its Brief tab.
// Delete, for the creator only, is a quiet control the row's press ignores.
ui::Component caseRow(const std::string& context, const Topic& t, long long now, bool withMeta,
                      bool canDelete) {
    const std::string id = idOf(t);
    ui::Component row = box("openBrief_" + context + "_" + id, {
        {"display", "flex"}, {"flex-direction", "row"}, {"align-items", "center"}, {"gap", spacing::Step(3)},
        {"padding", spacing::Pad(3, 1)}, {"border-bottom", "1px solid var(--line)"},
    });
    ComponentGenerator::addAttribute(&row, "data-click", "true");
    ComponentGenerator::addChild(&row, dot("caseDot_" + context + "_" + id, isOpen(t)));

    ui::Component middle = ComponentGenerator::createContainer("caseText_" + context + "_" + id, "", "", "", "", "", "", "");
    css(&middle, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)},
                  {"flex", "1 1 auto"}, {"min-width", "0"}});
    if (!nameOf(t).empty()) {
        ComponentGenerator::addChild(&middle, text("caseName_" + context + "_" + id, truncate(nameOf(t), 120),
            {{"color", "var(--text)"}, {"font-size", "14.5px"}, {"font-weight", "650"}, {"line-height", "1.4"},
             {"margin", "0"}, {"white-space", "nowrap"}, {"overflow", "hidden"}, {"text-overflow", "ellipsis"}}));
    }
    ComponentGenerator::addChild(&middle, text("caseTitle_" + context + "_" + id, truncate(titleOf(t), 140),
        {{"color", "var(--text)"}, {"font-size", "14.5px"}, {"font-weight", "400"}, {"line-height", "1.4"},
         {"margin", "0"}, {"white-space", "nowrap"}, {"overflow", "hidden"}, {"text-overflow", "ellipsis"}}));
    if (withMeta) {
        std::string meta = count(t.claim_count(), "claim", "claims") + kMiddot +
                           count(t.people_count(), "person", "people");
        const std::string moved = ago(t.last_moved_at(), now);
        if (!moved.empty()) meta += std::string(kMiddot) + "moved " + moved;
        ComponentGenerator::addChild(&middle, text("caseMeta_" + context + "_" + id, meta,
            {{"color", "var(--text-3)"}, {"font-size", "12.5px"}, {"font-weight", "400"}, {"margin", "0"}}));
    }
    int matchIndex = 0;
    for (const std::string& match : t.matched_claims()) {
        ComponentGenerator::addChild(&middle, text(
            "caseMatch_" + context + "_" + id + "_" + std::to_string(matchIndex++),
            "\"" + truncate(match, 150) + "\"",
            {{"color", "var(--text-3)"}, {"font-size", "12.5px"}, {"font-weight", "400"}, {"margin", "0"},
             {"font-style", "italic"}, {"white-space", "nowrap"}, {"overflow", "hidden"},
             {"text-overflow", "ellipsis"}}));
    }
    ComponentGenerator::addChild(&row, middle);

    ComponentGenerator::addChild(&row, text("caseTurn_" + context + "_" + id, turnOf(t),
        {{"color", "var(--text-2)"}, {"font-size", "13px"}, {"font-weight", "400"},
         {"margin", "0"}, {"white-space", "nowrap"}, {"flex", "0 0 auto"}}));
    if (canDelete) {
        ui::Component del = ComponentGenerator::createButton(
            "deleteDebateButton_" + id, "Delete", "", "", "", "", "", "", "text-xs");
        css(&del, {{"background", "transparent"}, {"border", "none"}, {"color", "var(--text-3)"},
                   {"flex", "0 0 auto"}});
        ComponentGenerator::addChild(&row, del);
    }
    return row;
}

ui::Component section(const std::string& id, const std::string& caption) {
    ui::Component s = box(id, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)}});
    ComponentGenerator::addChild(&s, text(id + "Caption", caption, kCaption));
    return s;
}

// Last moved first; the bigger debate first among equals.
void sortByMoved(std::vector<const Topic*>& topics) {
    std::stable_sort(topics.begin(), topics.end(), [](const Topic* a, const Topic* b) {
        if (a->last_moved_at() != b->last_moved_at()) return a->last_moved_at() > b->last_moved_at();
        return a->claim_count() > b->claim_count();
    });
}

// The featured case: the debate named by DEBATE_FEATURED_ID when it is set
// and exists, else the debate with the most claims (the oldest among equals).
const Topic* featuredOf(const std::vector<const Topic*>& topics) {
    if (const char* env = std::getenv("DEBATE_FEATURED_ID")) {
        const int wanted = std::atoi(env);
        for (const Topic* t : topics) {
            if (wanted > 0 && t->debate_root_claim_id() == wanted) return t;
        }
    }
    const Topic* best = nullptr;
    for (const Topic* t : topics) {
        if (best == nullptr || t->claim_count() > best->claim_count() ||
            (t->claim_count() == best->claim_count() &&
             t->debate_root_claim_id() < best->debate_root_claim_id())) {
            best = t;
        }
    }
    return best;
}



// The reader's 1v1 matches, the ones waiting on them first.
// ---- The hub: the page a reader lands on ----------------------------------
//
// Laid out after Roger's hub mockup (index.css .hub-*): a greeting row with
// what is waiting and the buttons, then two columns. Signed in: "Your turn"
// (every reply the reader owes and every 1v1 match waiting on them) and
// "Your debates", featured debates at the side. A guest: the featured debate
// and the others, with what the site is and how to start one at the side.
// Each item is a card: a bold title, one muted line (a status pill first),
// and a blue word for what pressing it does.

ui::Component classed(const std::string& id, const std::string& cls) {
    return ComponentGenerator::createContainer(id, "own-style " + cls, "", "", "", "", "", "");
}

ui::Component words(const std::string& id, const std::string& text, const std::string& cls) {
    return ComponentGenerator::createText(id, text, "", "", "", "own-style " + cls);
}

// A status pill: a word with its colour, never a colour alone. "tone" is
// open (amber), settled (green), accent or quiet.
ui::Component statusPill(const std::string& id, const std::string& text, const std::string& tone) {
    return words(id, text, "hub-pill hub-pill-" + tone);
}

// The pill for one debate: what a reader would want to know first.
ui::Component debatePill(const std::string& id, const Topic& t) {
    if (!t.duel_line().empty()) return statusPill(id, "Match", "accent");
    if (t.open_challenge_count() > 0) {
        return statusPill(id, std::to_string(t.open_challenge_count()) + " unanswered", "open");
    }
    return statusPill(id, "All answered", "settled");
}

// A blue word at the card's right: what pressing the card does. Pressing the
// card is the press; this is only its label.
ui::Component goWord(const std::string& id, const std::string& label) {
    return words(id, label, "hub-go");
}

// A text-style button: the same blue word, when it is its own press.
ui::Component goButton(const std::string& id, const std::string& label) {
    ui::Component b = ComponentGenerator::createButton(id, label, "", "", "", "", "", "", "");
    css(&b, {{"background", "transparent"}, {"border", "none"}, {"padding", "0"}, {"color", "var(--accent)"},
             {"font-weight", "600"}, {"font-size", "14.5px"}, {"white-space", "nowrap"}, {"flex", "0 0 auto"},
             {"cursor", "pointer"}});
    return b;
}

// The two kinds of button in the greeting row: filled, and outlined.
ui::Component bigButton(const std::string& id, const std::string& label, bool filled) {
    ui::Component b = ComponentGenerator::createButton(
        id, label, "", filled ? "bg-blue-600" : "bg-transparent", "", "", "", "", "");
    css(&b, {{"padding", spacing::Pad(3, 4)}, {"border-radius", "8px"}, {"font-weight", "600"}, {"font-size", "15px"},
             {"border", "1px solid var(--accent)"}, {"background", filled ? "var(--accent)" : "transparent"},
             {"color", filled ? "var(--on-accent)" : "var(--accent)"}, {"height", "auto"}});
    return b;
}

// One card: title, details line (pill first), the blue word.
ui::Component itemCard(const std::string& id, bool clickable, bool turn, const std::string& title,
                       ui::Component* pill, const std::string& details, ui::Component action) {
    ui::Component card = classed(id, std::string("hub-item") + (turn ? " hub-turn" : ""));
    if (clickable) ComponentGenerator::addAttribute(&card, "data-click", "true");
    ui::Component body = classed(id + "Body", "hub-item-body");
    ComponentGenerator::addChild(&body, words(id + "Title", title, "hub-item-title"));
    ui::Component line = classed(id + "Line", "hub-item-line");
    if (pill != nullptr) ComponentGenerator::addChild(&line, *pill);
    if (!details.empty()) ComponentGenerator::addChild(&line, words(id + "Details", details, "hub-item-details"));
    ComponentGenerator::addChild(&body, line);
    ComponentGenerator::addChild(&card, body);
    ComponentGenerator::addChild(&card, action);
    return card;
}

// One debate as a card; the whole card opens it on its Brief.
ui::Component debateItem(const std::string& context, const Topic& t, long long now, const std::string& go,
                         bool canDelete, const std::string& lead = "") {
    const std::string id = idOf(t);
    const std::string key = context + "_" + id;
    std::string details = lead;
    auto add = [&](const std::string& part) {
        if (part.empty()) return;
        details += (details.empty() ? "" : kMiddot) + part;
    };
    if (!t.duel_line().empty()) {
        add(t.duel_line());
    } else {
        add(count(t.claim_count(), "claim", "claims"));
        add(count(t.people_count(), "person", "people"));
        const std::string moved = ago(t.last_moved_at(), now);
        if (!moved.empty()) add("moved " + moved);
    }
    ui::Component pill = debatePill("hubPill_" + key, t);
    std::string title = nameOf(t).empty() ? titleOf(t) : nameOf(t);
    if (!t.duel_line().empty()) title = "1v1: \xE2\x80\x9C" + titleOf(t) + "\xE2\x80\x9D";
    ui::Component action = goWord("hubGo_" + key, go);
    if (canDelete) {
        // Delete is its own quiet press beside the blue word.
        ui::Component both = classed("hubActions_" + key, "hub-actions");
        ui::Component del = ComponentGenerator::createButton(
            "deleteDebateButton_" + id, "Delete", "", "", "", "", "", "", "text-xs");
        css(&del, {{"background", "transparent"}, {"border", "none"}, {"color", "var(--text-3)"}, {"padding", "0"}});
        ComponentGenerator::addChild(&both, del);
        ComponentGenerator::addChild(&both, action);
        action = both;
    }
    return itemCard("openBrief_" + key, true, false, truncate(title, 160), &pill, details, action);
}

// A section: the small uppercase label, a count when asked, then its cards.
ui::Component hubSection(const std::string& id, const std::string& caption, int badge) {
    ui::Component s = classed(id, "hub-block");
    ui::Component head = classed(id + "Head", "hub-h2");
    ComponentGenerator::addChild(&head, words(id + "Caption", caption, "hub-h2-text"));
    if (badge > 0) ComponentGenerator::addChild(&head, words(id + "Count", std::to_string(badge), "hub-count"));
    ComponentGenerator::addChild(&s, head);
    return s;
}

ui::Component moreLink(const std::string& id, const std::string& label) {
    ui::Component b = linkButton(id, label);
    css(&b, {{"font-weight", "600"}, {"font-size", "14.5px"}});
    return b;
}

// ---- Explore: search every debate ------------------------------------------
//
// Laid out after Roger's Explore mockup (explore-page-mockup.html, index.css
// .explore-*): a heading, one big search box, the topic row, a bar with the
// count, filters and sort, then the debates as a grid of cards that uses the
// page's width. The search is the plain one: the query, as typed, anywhere in
// a debate's title or claims. Topics are not built yet; their row says so
// and does nothing.

// A filter or sort chip: a server press; the lit one is the current choice.
ui::Component exploreChip(const std::string& id, const std::string& label, bool active) {
    ui::Component b = ComponentGenerator::createButton(id, label, "", "", "", "", "", "", "");
    css(&b, {{"background", active ? "var(--accent-soft)" : "var(--panel-2)"},
             {"border", active ? "1px solid var(--accent)" : "1px solid transparent"},
             {"color", active ? "var(--accent-hover)" : "var(--text-2)"}, {"border-radius", "999px"},
             {"padding", spacing::Pad(1, 3)}, {"font-size", "14px"}, {"font-weight", "600"},
             {"height", "auto"}, {"cursor", "pointer"}, {"white-space", "nowrap"}});
    return b;
}

// One debate as a card: its name (or main claim), the main claim and the
// open challenge nearest it when there is one, then a line with the pill,
// who takes part, its size and when it last moved. Every line is the
// debate's own record; nothing is summed up for it.
ui::Component exploreCard(const Topic& t, long long now, bool canDelete) {
    const std::string id = idOf(t);
    const std::string key = "explore_" + id;
    ui::Component card = classed("openBrief_" + key, "explore-card");
    ComponentGenerator::addAttribute(&card, "data-click", "true");

    const bool named = !nameOf(t).empty();
    ComponentGenerator::addChild(&card, words("exploreTitle_" + id,
        truncate(named ? nameOf(t) : titleOf(t), 220), "explore-card-title"));
    if (named && !t.root_text().empty()) {
        ComponentGenerator::addChild(&card, words("exploreClaim_" + id,
            "Main claim: " + truncate(t.root_text(), 260), "explore-card-line"));
    }
    if (t.unresolved() && !t.hinge_text().empty() && t.hinge_text() != t.root_text()) {
        ComponentGenerator::addChild(&card, words("exploreOpen_" + id,
            "Not answered yet: " + truncate(t.hinge_text(), 220), "explore-card-line"));
    }
    int matchIndex = 0;
    for (const std::string& match : t.matched_claims()) {
        ComponentGenerator::addChild(&card, words("exploreMatch_" + id + "_" + std::to_string(matchIndex++),
            "\xE2\x80\x9C" + truncate(match, 200) + "\xE2\x80\x9D", "explore-card-match"));
    }

    ui::Component meta = classed("exploreMeta_" + id, "explore-card-meta");
    ComponentGenerator::addChild(&meta, debatePill("explorePill_" + id, t));
    // Who takes part: the first two with a stance on the main claim, then
    // how many more people have a claim or a stance in it.
    std::string who;
    int named_people = 0;
    for (const std::string& name : t.involved()) {
        if (name.empty() || named_people == 2) continue;
        who += (who.empty() ? "" : ", ") + name;
        ++named_people;
    }
    const int more = t.people_count() - named_people;
    if (!who.empty()) {
        if (more > 0) who += " + " + std::to_string(more) + " more";
        ComponentGenerator::addChild(&meta, words("exploreWho_" + id, who, "explore-card-who"));
    }
    std::string size = count(t.claim_count(), "claim", "claims");
    const std::string moved = ago(t.last_moved_at(), now);
    if (!moved.empty()) size += std::string(" \xC2\xB7 ") + "moved " + moved;
    ComponentGenerator::addChild(&meta, words("exploreSize_" + id, size, "explore-card-size"));
    ui::Component end = classed("exploreEnd_" + id, "explore-card-end");
    if (canDelete) {
        ui::Component del = ComponentGenerator::createButton(
            "deleteDebateButton_" + id, "Delete", "", "", "", "", "", "", "text-xs");
        css(&del, {{"background", "transparent"}, {"border", "none"}, {"color", "var(--text-3)"}, {"padding", "0"}});
        ComponentGenerator::addChild(&end, del);
    }
    ComponentGenerator::addChild(&end, goWord("exploreGo_" + id, "Read"));
    ComponentGenerator::addChild(&meta, end);
    ComponentGenerator::addChild(&card, meta);
    return card;
}

// Explore's Debates | People switch.
ui::Component exploreSwitch(bool people) {
    ui::Component sw = classed("exploreSwitch", "explore-switch");
    for (const auto& c : std::vector<std::pair<std::string, std::string>>{{"debates", "Debates"}, {"people", "People"}}) {
        const bool on = (c.first == "people") == people;
        ui::Component b = ComponentGenerator::createButton("exploreMode_" + c.first, c.second, "", "", "", "", "", "",
                                                           on ? "explore-switch-on" : "");
        css(&b, {{"background", on ? "var(--accent-soft)" : "transparent"}, {"border", "none"},
                 {"color", on ? "var(--accent-hover)" : "var(--text-2)"}, {"border-radius", "6px"},
                 {"padding", spacing::Pad(1, 3)}, {"font-size", "14.5px"}, {"font-weight", "600"}, {"height", "auto"}});
        ComponentGenerator::addChild(&sw, b);
    }
    return sw;
}

// A round initial for a person, its colour picked from their id.
ui::Component avatar(const std::string& id, const std::string& name, int userId, const std::string& size) {
    // The first character, whole (a display name may start with "É").
    size_t length = 1;
    if (!name.empty()) {
        const unsigned char lead = static_cast<unsigned char>(name[0]);
        length = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    }
    std::string initial = name.empty() ? "?" : name.substr(0, length);
    if (!initial.empty() && initial[0] >= 'a' && initial[0] <= 'z') initial[0] = static_cast<char>(initial[0] - 32);
    return words(id, initial, "avatar avatar-" + size + " tone-" + std::to_string(((userId % 8) + 8) % 8));
}

// ---- Explore: People --------------------------------------------------------
// Everyone in a debate anyone can open, and 1v1 players
// (HomePageResponseGenerator PeopleBuilder), matched by part of a name.
void addPeopleTab(ui::Component* page, const rendering_info::HomePageRenderingInfo& info) {
    const std::string& query = info.home_view().people_query();
    ui::Component wrap = classed("exploreWrap", "explore-wrap");
    ui::Component head = classed("exploreHead", "hub-hello explore-head");
    ui::Component greet = classed("exploreGreeting", "hub-greeting");
    ComponentGenerator::addChild(&greet, words("exploreHeading", "Explore people", "hub-h1"));
    ComponentGenerator::addChild(&greet, words("exploreSubheading",
        "Find someone by name and see what they've argued.", "hub-sub"));
    ComponentGenerator::addChild(&head, greet);
    ui::Component actions = classed("exploreButtons", "hub-buttons");
    ComponentGenerator::addChild(&actions, exploreSwitch(true));
    ComponentGenerator::addChild(&head, actions);
    ComponentGenerator::addChild(&wrap, head);

    ui::Component search = classed("peopleSearch", "explore-search");
    ui::Component inputWrap = classed("peopleSearchInputWrap", "explore-search-box");
    ComponentGenerator::addChild(&inputWrap, ComponentGenerator::createInput(
        "peopleSearchInput", "Search by name", "people", "", "", "", "", "", "explore-input", query));
    ComponentGenerator::addChild(&search, inputWrap);
    ComponentGenerator::addChild(&search, bigButton("peopleSearchButton", "Search", true));
    if (!query.empty()) ComponentGenerator::addChild(&search, bigButton("peopleClearSearch", "Clear", false));
    ComponentGenerator::addChild(&wrap, search);

    const int total = info.people_total();
    ui::Component bar = classed("peopleBar", "explore-bar");
    std::string countLine = count(total, "person", "people");
    if (info.people_size() < total) countLine += " (showing " + std::to_string(info.people_size()) + "; search to narrow it)";
    ComponentGenerator::addChild(&bar, words("peopleCount", countLine, "hub-h2-text"));
    ComponentGenerator::addChild(&wrap, bar);

    const bool duels = site_switches::DuelsOn();
    if (info.people_size() == 0) {
        ui::Component empty = classed("peopleEmpty", "explore-empty");
        ComponentGenerator::addChild(&empty, words("peopleEmptyTitle",
            query.empty() ? "Nobody has taken part in a debate yet." : "Nobody's name contains \xE2\x80\x9C" + query + "\xE2\x80\x9D.",
            "explore-empty-title"));
        if (!query.empty()) {
            ComponentGenerator::addChild(&empty, words("peopleEmptyText",
                "The search looks for these letters in a username, exactly as typed.", "explore-empty-text"));
        }
        ComponentGenerator::addChild(&wrap, empty);
    } else {
        ui::Component grid = classed("peopleList", "people-grid");
        for (const auto& person : info.people()) {
            const std::string id = std::to_string(person.user_id());
            const bool site = person.kind() == "site";
            const bool voice = person.kind() == "voice" || site;
            ui::Component card = classed("openProfile_people_" + id, "person-card");
            ComponentGenerator::addAttribute(&card, "data-click", "true");
            ui::Component row = classed("personRow_" + id, "person-row");
            const std::string shown = person.display_name().empty() ? person.username() : person.display_name();
            ComponentGenerator::addChild(&row, avatar("personAvatar_" + id, shown, person.user_id(), "md"));
            ui::Component who = classed("personWho_" + id, "person-who");
            ui::Component nameRow = classed("personNameRow_" + id, "person-name-row");
            ComponentGenerator::addChild(&nameRow, words("personName_" + id, shown, "person-name"));
            ComponentGenerator::addChild(&who, nameRow);
            if (voice) {
                ui::Component tagRow = classed("personTagRow_" + id, "person-name-row");
                ComponentGenerator::addChild(&tagRow, statusPill("personTag_" + id, site ? "Site account" : "Quoted, not a member", "quiet"));
                ComponentGenerator::addChild(&who, tagRow);
            } else {
                // Members have a handle: their username.
                ComponentGenerator::addChild(&who, words("personSub_" + id,
                    "@" + person.username() + (person.kind() == "closed" ? std::string(kMiddot) + "account closed" : ""),
                    "person-sub"));
            }
            ComponentGenerator::addChild(&row, who);
            ComponentGenerator::addChild(&card, row);
            std::string line = site ? "Drafted " + count(person.debates(), "debate", "debates")
                             : voice ? "Quoted in " + count(person.debates(), "debate", "debates")
                                     : count(person.debates(), "debate", "debates");
            line += std::string(kMiddot) + std::to_string(person.open_challenges()) + " waiting on them";
            if (duels && !voice) line += std::string(kMiddot) + count(person.matches(), "match", "matches");
            ComponentGenerator::addChild(&card, words("personLine_" + id, line, "person-line"));
            ComponentGenerator::addChild(&grid, card);
        }
        ComponentGenerator::addChild(&wrap, grid);
    }
    ComponentGenerator::addChild(page, wrap);
}

void addExploreTab(ui::Component* page, const std::vector<const Topic*>& topics,
                   const rendering_info::HomePageRenderingInfo& info, long long now,
                   const std::function<bool(const Topic&)>& canDelete) {
    const user_engagement::HomeView& view = info.home_view();
    const std::string& filter = view.explore_filter();
    const std::string& query = view.explore_query();
    const bool byClaims = view.explore_sort() == "claims";
    ui::Component wrap = classed("exploreWrap", "explore-wrap");

    // The heading, with the same "+ New debate" as the hub's.
    ui::Component head = classed("exploreHead", "hub-hello explore-head");
    ui::Component greet = classed("exploreGreeting", "hub-greeting");
    ComponentGenerator::addChild(&greet, words("exploreHeading", "Explore debates", "hub-h1"));
    ComponentGenerator::addChild(&greet, words("exploreSubheading",
        "Search every debate by the words in its title or its claims.", "hub-sub"));
    ComponentGenerator::addChild(&head, greet);
    ui::Component actions = classed("exploreButtons", "hub-buttons");
    ComponentGenerator::addChild(&actions, exploreSwitch(false));
    if (info.can_create_or_join_debates()) {
        // A guest's press opens the sign-in modal first (a pending action).
        ComponentGenerator::addChild(&actions, bigButton("startDebateButton", "+ New debate", true));
    }
    ComponentGenerator::addChild(&head, actions);
    ComponentGenerator::addChild(&wrap, head);

    // The search box and its button (Enter in the box sends it too).
    ui::Component search = classed("exploreSearch", "explore-search");
    ui::Component inputWrap = classed("exploreSearchInputWrap", "explore-search-box");
    ComponentGenerator::addChild(&inputWrap, ComponentGenerator::createInput(
        "exploreSearchInput", "Search titles and claims, for example \xE2\x80\x9C" "CO2\xE2\x80\x9D", "query",
        "", "", "", "", "", "explore-input", query));
    ComponentGenerator::addChild(&search, inputWrap);
    ComponentGenerator::addChild(&search, bigButton("exploreSearchButton", "Search", true));
    if (!query.empty()) ComponentGenerator::addChild(&search, bigButton("exploreClearSearch", "Clear", false));
    ComponentGenerator::addChild(&wrap, search);

    // Topics: work in progress. "All" is what the list shows; the rest is a
    // marked placeholder, not a press, and names no topic.
    ui::Component topicRow = classed("exploreTopics", "explore-topics");
    ComponentGenerator::addChild(&topicRow, words("exploreTopicsLabel", "Topics", "explore-label"));
    ComponentGenerator::addChild(&topicRow, words("exploreTopicAll", "All", "explore-topic explore-topic-on"));
    ui::Component wip = classed("exploreTopicsWip", "explore-topic explore-topic-wip");
    ComponentGenerator::addChild(&wip, words("exploreTopicsWipText", "Browse by topic", "explore-topic-wip-text"));
    ComponentGenerator::addChild(&wip, words("exploreTopicsWipTag", "WIP", "explore-wip-tag"));
    ComponentGenerator::addChild(&topicRow, wip);
    ComponentGenerator::addChild(&wrap, topicRow);

    std::vector<const Topic*> shown;
    for (const Topic* t : topics) {
        if (!query.empty() && !t->search_match()) continue;
        if (filter == "open" && !isOpen(*t)) continue;
        if (filter == "settled" && isOpen(*t)) continue;
        if (filter == "waiting" && t->owing_size() == 0) continue;
        shown.push_back(t);
    }
    sortByMoved(shown);
    if (byClaims) {
        std::stable_sort(shown.begin(), shown.end(), [](const Topic* a, const Topic* b) {
            return a->claim_count() > b->claim_count();
        });
    }

    // The count on the left; filters and sort on the right.
    ui::Component bar = classed("exploreBar", "explore-bar");
    ComponentGenerator::addChild(&bar, words("exploreCount",
        count(static_cast<int>(shown.size()), "debate", "debates"), "hub-h2-text"));
    ui::Component controls = classed("exploreControls", "explore-controls");
    ui::Component filters = classed("exploreFilters", "explore-group");
    ComponentGenerator::addChild(&filters, words("exploreFilterLabel", "Show", "explore-label"));
    ComponentGenerator::addChild(&filters, exploreChip("exploreFilter_all", "All", filter.empty()));
    ComponentGenerator::addChild(&filters, exploreChip("exploreFilter_open", "Open", filter == "open"));
    ComponentGenerator::addChild(&filters, exploreChip("exploreFilter_settled", "Settled", filter == "settled"));
    ComponentGenerator::addChild(&filters, exploreChip("exploreFilter_waiting", "Waiting on someone", filter == "waiting"));
    ComponentGenerator::addChild(&controls, filters);
    ui::Component sorts = classed("exploreSorts", "explore-group");
    ComponentGenerator::addChild(&sorts, words("exploreSortLabel", "Sort", "explore-label"));
    ComponentGenerator::addChild(&sorts, exploreChip("exploreSort_moved", "Latest move", !byClaims));
    ComponentGenerator::addChild(&sorts, exploreChip("exploreSort_claims", "Most claims", byClaims));
    ComponentGenerator::addChild(&controls, sorts);
    ComponentGenerator::addChild(&bar, controls);
    ComponentGenerator::addChild(&wrap, bar);

    if (shown.empty()) {
        ui::Component empty = classed("exploreEmpty", "explore-empty");
        ComponentGenerator::addChild(&empty, words("exploreEmptyTitle",
            query.empty() ? "No debate matches this filter." : "No debate matches \xE2\x80\x9C" + truncate(query, 60) + "\xE2\x80\x9D yet.",
            "explore-empty-title"));
        ComponentGenerator::addChild(&empty, words("exploreEmptyText",
            query.empty() ? "Try another filter, or show all debates."
            : info.can_create_or_join_debates() ? "The search looks for the words exactly as typed. Try a shorter word, or start this debate yourself with + New debate."
                                                : "The search looks for the words exactly as typed. Try a shorter word.",
            "explore-empty-text"));
        ComponentGenerator::addChild(&wrap, empty);
    } else {
        ui::Component grid = classed("exploreList", "explore-grid");
        for (const Topic* t : shown) ComponentGenerator::addChild(&grid, exploreCard(*t, now, canDelete(*t)));
        ComponentGenerator::addChild(&wrap, grid);
    }
    ComponentGenerator::addChild(page, wrap);
}

// "Your turn": each reply the reader owes, then each match waiting on them.
std::vector<ui::Component> turnItems(const std::vector<const Topic*>& mine, const std::vector<const Topic*>& matches) {
    std::vector<ui::Component> items;
    for (const Topic* t : mine) {
        for (const auto& owed : t->owed_to_viewer()) {
            const std::string key = idOf(*t) + "_" + std::to_string(owed.claim_id());
            items.push_back(itemCard("waitingRow_" + key, false, true,
                "A challenge to your claim in \xE2\x80\x9C" + truncate(titleOf(*t), 80) + "\xE2\x80\x9D", nullptr,
                "\xE2\x80\x9C" + truncate(owed.text(), 160) + "\xE2\x80\x9D",
                goButton("answerChallenge_" + key, "Reply")));
        }
    }
    for (const Topic* t : matches) {
        if (!t->duel_your_turn()) continue;
        const std::string id = idOf(*t);
        items.push_back(itemCard("openBrief_duel_" + id, true, true,
            "1v1: \xE2\x80\x9C" + truncate(titleOf(*t), 120) + "\xE2\x80\x9D", nullptr, t->duel_line(),
            goWord("matchGo_" + id, "Take turn")));
    }
    return items;
}

// The debates beside the featured one: real cases first (3 claims or more).
std::vector<const Topic*> otherCases(const std::vector<const Topic*>& topics, const Topic* featured) {
    std::vector<const Topic*> others;
    for (const Topic* t : topics) {
        if (t != featured && t->claim_count() >= 3) others.push_back(t);
    }
    if (others.empty()) {
        for (const Topic* t : topics) {
            if (t != featured) others.push_back(t);
        }
    }
    sortByMoved(others);
    return others;
}

void addHub(ui::Component* page, const std::vector<const Topic*>& topics, std::vector<const Topic*> matches,
            const rendering_info::HomePageRenderingInfo& info, long long now, bool visitor,
            const std::function<bool(const Topic&)>& canDelete) {
    const Topic* featured = featuredOf(topics);
    ui::Component wrap = classed("hubWrap", "hub-wrap");

    std::vector<const Topic*> mine;
    std::vector<ui::Component> turn;
    if (!visitor) {
        for (const Topic* t : topics) {
            if (t->viewer_is_member() || t->owed_to_viewer_size() > 0) mine.push_back(t);
        }
        sortByMoved(mine);
        std::stable_sort(matches.begin(), matches.end(), [](const Topic* a, const Topic* b) {
            return a->last_moved_at() > b->last_moved_at();
        });
        turn = turnItems(mine, matches);
    }

    // The greeting row.
    ui::Component hello = classed("hubHello", "hub-hello");
    ui::Component greet = classed("hubGreeting", "hub-greeting");
    const int waiting = static_cast<int>(turn.size());
    ComponentGenerator::addChild(&greet, words("hubTitle", visitor ? "Welcome" : "Welcome back", "hub-h1"));
    ComponentGenerator::addChild(&greet, words("hubSubtitle",
        visitor ? "Read any debate as a guest. Sign in to start your own."
        : waiting == 0 ? "Nothing is waiting on you."
        : waiting == 1 ? "1 thing is waiting on you."
        : std::to_string(waiting) + " things are waiting on you.", "hub-sub"));
    ComponentGenerator::addChild(&hello, greet);
    ui::Component actions = classed("hubButtons", "hub-buttons");
    if (info.can_create_or_join_debates()) {
        // A guest's press opens the sign-in modal first (a pending action).
        ComponentGenerator::addChild(&actions, bigButton("startDebateButton", "+ New debate", true));
    }
    if (visitor) ComponentGenerator::addChild(&actions, bigButton("openSignInButton", "Sign in", false));
    ComponentGenerator::addChild(&hello, actions);
    ComponentGenerator::addChild(&wrap, hello);

    ui::Component grid = classed("hubGrid", "hub-grid");
    ui::Component main = classed("hubMain", "hub-col");
    ui::Component side = classed("hubSide", "hub-col");
    const std::vector<const Topic*> others = otherCases(topics, featured);

    // One layout for everyone (Roger, Dec 22): a guest sees the same
    // sections in the same places, with a line saying why theirs are empty.
    ui::Component yourTurn = hubSection("waitingOnYou", "Your turn", waiting);
    for (auto& item : turn) ComponentGenerator::addChild(&yourTurn, item);
    if (turn.empty()) {
        ComponentGenerator::addChild(&yourTurn, words("waitingEmpty",
            visitor ? "You're not signed in, so nothing is waiting on you. Sign in to answer challenges to your claims."
                    : "Nothing is waiting on you.",
            "hub-empty"));
    }
    ComponentGenerator::addChild(&main, yourTurn);

    // Your debates and your matches, newest move first.
    std::vector<const Topic*> yours;
    for (const Topic* t : mine) {
        if (t->viewer_is_member()) yours.push_back(t);
    }
    for (const Topic* t : matches) {
        if (!visitor) yours.push_back(t);
    }
    sortByMoved(yours);
    ui::Component list = hubSection("yourDebates", "Your debates", 0);
    for (const Topic* t : yours) {
        // A match can be deleted only before anyone joins it.
        const bool del = canDelete(*t) && (t->duel_line().empty() || t->duel_waiting());
        ComponentGenerator::addChild(&list, debateItem(t->duel_line().empty() ? "mine" : "duel", *t, now, "Open", del));
    }
    if (yours.empty()) {
        ComponentGenerator::addChild(&list, words("yourDebatesEmpty",
            visitor ? "You're not signed in, so you have no debates yet. You can read any debate as a guest; sign in to start your own or take part."
                    : "You're not in any debates yet. Open a featured one and make a move, or start your own.",
            "hub-empty"));
    }
    ComponentGenerator::addChild(&main, list);

    ui::Component feat = hubSection("featuredDebates", "Featured debates", 0);
    if (featured != nullptr) {
        ComponentGenerator::addChild(&feat, debateItem("featured", *featured, now, "Read", false, "Featured"));
    } else {
        ComponentGenerator::addChild(&feat, words("debateShelfEmpty", "No debates yet.", "hub-empty"));
    }
    for (size_t i = 0; i < others.size() && i < 3; ++i) {
        ComponentGenerator::addChild(&feat, debateItem("other", *others[i], now, "Read", false));
    }
    ComponentGenerator::addChild(&feat, moreLink("homeTab_explore_all", "Explore all debates"));
    ComponentGenerator::addChild(&side, feat);

    // A guest's one extra: what the site is, under everything else so
    // nothing above it moves.
    if (visitor) {
        ui::Component about = hubSection("hubAboutSite", "What this is", 0);
        ui::Component card = classed("hubAboutCard", "hub-note");
        ComponentGenerator::addChild(&card, words("siteIntro", kSiteIntro, "hub-note-text"));
        ComponentGenerator::addChild(&card, moreLink("homeTab_about_hub", "How it works"));
        // The walkthrough: a guest's press opens the sign-in modal and is
        // replayed once they are signed in (START_TUTORIAL is a pending action).
        const std::string walkthrough = tutorials::DefaultName();
        if (info.can_create_or_join_debates() && !walkthrough.empty()) {
            ComponentGenerator::addChild(&card,
                moreLink("startTutorialButton_" + walkthrough, "New here? Watch one get built"));
        }
        ComponentGenerator::addChild(&about, card);
        ComponentGenerator::addChild(&side, about);
    }
    ComponentGenerator::addChild(&grid, main);
    ComponentGenerator::addChild(&grid, side);
    ComponentGenerator::addChild(&wrap, grid);
    ComponentGenerator::addChild(page, wrap);
}

// ---- About: what the site is, shown with a real exchange -------------------
//
// Laid out after Roger's home page mockup (index.css .about-*). Everything
// quoted is the featured debate's own: its first step challenge
// (HomePageResponseGenerator fillStepExample), the claims on either side of
// the step, and the words from each one's first source, verbatim.

// One card of the exchange: who and what they did (with a tag), their words,
// the source. depth indents it under the card it answers.
ui::Component exchangeCard(const std::string& id, const moderator_to_vr::ExampleClaim& c, const std::string& did,
                           ui::Component* tag, int depth) {
    ui::Component card = classed(id, "about-card about-depth-" + std::to_string(depth));
    ui::Component who = classed(id + "Who", "about-who");
    if (!c.who().empty()) ComponentGenerator::addChild(&who, words(id + "Name", c.who(), "about-who-name"));
    ComponentGenerator::addChild(&who, words(id + "Did", did, "about-who-did"));
    if (tag != nullptr) ComponentGenerator::addChild(&who, *tag);
    ComponentGenerator::addChild(&card, who);
    ComponentGenerator::addChild(&card, words(id + "Text",
        "\xE2\x80\x9C" + (c.quote().empty() ? c.text() : c.quote()) + "\xE2\x80\x9D", "about-card-text"));
    if (!c.url().empty()) {
        ui::Component src = words(id + "Source", "Source", "about-src");
        ComponentGenerator::addAttribute(&src, "data-href", c.url());
        ComponentGenerator::addChild(&card, src);
    }
    return card;
}

ui::Component aboutSection(const std::string& id, const std::string& caption) {
    ui::Component s = classed(id, "about-section");
    ComponentGenerator::addChild(&s, words(id + "Caption", caption, "hub-h2-text about-h2"));
    return s;
}

void addAbout(ui::Component* page, const std::vector<const Topic*>& topics) {
    const Topic* featured = featuredOf(topics);
    const bool example = featured != nullptr && featured->has_step_example();
    const moderator_to_vr::StepExample& ex =
        example ? featured->step_example() : moderator_to_vr::StepExample::default_instance();
    ui::Component wrap = classed("aboutWrap", "about-wrap");

    // The top: what the tool is, then an example from the featured debate,
    // the claim and the step it takes, each with where it stands (Roger,
    // Dec 22: "a description about the tool at the top then say like
    // example").
    ui::Component hero = classed("aboutHero", "about-hero");
    ComponentGenerator::addChild(&hero, words("aboutTitle", "DebateTool", "about-title"));
    ComponentGenerator::addChild(&hero, words("aboutSub",
        "DebateTool lays out a public argument as claims, challenges and replies, in each person's own words with "
        "a link to where they said it, so you can see what follows from what, and what nobody has answered.",
        "about-sub"));
    ComponentGenerator::addChild(&hero, words("aboutFree", "Free. No account needed to read.", "about-note"));
    if (example) {
        ui::Component box = classed("aboutExample", "about-example");
        ComponentGenerator::addChild(&box, words("aboutExampleLabel", "Example", "hub-h2-text"));
        ui::Component h1 = classed("aboutHeadline", "about-h1");
        ui::Component line1 = classed("aboutPremise", "about-line");
        ComponentGenerator::addChild(&line1, words("aboutPremiseText", ex.premise().text(), "about-line-text"));
        ComponentGenerator::addChild(&line1, ex.premise_challenged()
            ? words("aboutPremiseTag", "Disputed", "about-tag hub-pill-open")
            : words("aboutPremiseTag", "Not disputed", "about-tag hub-pill-settled"));
        ComponentGenerator::addChild(&h1, line1);
        ui::Component line2 = classed("aboutConclusion", "about-line");
        ComponentGenerator::addChild(&line2, words("aboutConclusionText", "So: " + ex.conclusion().text(),
            "about-line-text"));
        ComponentGenerator::addChild(&line2, words("aboutConclusionTag",
            ex.challenge().who().empty() ? "Doesn't follow?" : "Doesn't follow, says " + ex.challenge().who(),
            "about-tag hub-pill-open"));
        ComponentGenerator::addChild(&h1, line2);
        ComponentGenerator::addChild(&box, h1);
        ui::Component see = bigButton("openBrief_about_" + idOf(*featured), "See this debate", true);
        css(&see, {{"padding", spacing::Pad(3, 5)}, {"font-size", "16px"}, {"align-self", "flex-start"}});
        ComponentGenerator::addChild(&box, see);
        ComponentGenerator::addChild(&hero, box);
    } else if (featured != nullptr) {
        ui::Component see = bigButton("openBrief_about_" + idOf(*featured), "See a debate", true);
        css(&see, {{"padding", spacing::Pad(3, 5)}, {"font-size", "16px"}, {"align-self", "flex-start"}});
        ComponentGenerator::addChild(&hero, see);
    }
    ComponentGenerator::addChild(&wrap, hero);

    // The three rules.
    ui::Component rulesSection = aboutSection("aboutRulesSection", "Three rules");
    ui::Component rules = classed("aboutRules", "about-rules");
    const std::vector<std::pair<std::string, std::string>> kRules = {
        {"Real words, with a source.",
         "Every claim is someone's own, with the exact words and a link to where they said them."},
        {"No winner is named.", "The site shows who answered what. It never says who is right."},
        {"Silence is shown.", "You can see who has not replied to what."},
    };
    int i = 0;
    for (const auto& rule : kRules) {
        const std::string id = "aboutRule" + std::to_string(i++);
        ui::Component r = classed(id, "about-rule");
        ComponentGenerator::addChild(&r, words(id + "Title", rule.first, "about-rule-title"));
        ComponentGenerator::addChild(&r, words(id + "Text", rule.second, "about-rule-text"));
        ComponentGenerator::addChild(&rules, r);
    }
    ComponentGenerator::addChild(&rulesSection, rules);
    ComponentGenerator::addChild(&wrap, rulesSection);

    // The exchange behind the example, in their own words.
    if (example) {
        ui::Component s = aboutSection("aboutExchange", "What an exchange looks like");
        ui::Component cards = classed("aboutExchangeCards", "about-exchange");
        ui::Component premiseTag = ex.premise_challenged()
            ? words("aboutCardPremiseTag", "Disputed", "about-kind hub-pill-open")
            : words("aboutCardPremiseTag", "Not disputed", "about-kind hub-pill-settled");
        ComponentGenerator::addChild(&cards, exchangeCard("aboutQuotePremise", ex.premise(), "claims", &premiseTag, 0));
        ui::Component stepTag = words("aboutCardStepTag", "Doesn't follow", "about-kind hub-pill-open");
        ComponentGenerator::addChild(&cards, exchangeCard("aboutQuoteChallenge", ex.challenge(),
            "challenges the step", &stepTag, 1));
        if (ex.has_reply()) {
            ComponentGenerator::addChild(&cards, exchangeCard("aboutQuoteReply", ex.reply(),
                ex.reply_to_reason() ? "replies to the reason given for it" : "replies", nullptr, 2));
        } else {
            // Silence is shown.
            ui::Component none = classed("aboutNoReply", "about-card about-depth-2 about-waiting");
            ComponentGenerator::addChild(&none, words("aboutNoReplyWho", "No reply yet", "about-who-did"));
            ComponentGenerator::addChild(&none, words("aboutNoReplyText",
                "Waiting for " + (ex.premise().who().empty() ? std::string("an answer") : ex.premise().who()) +
                " to answer this challenge.", "about-card-text"));
            ComponentGenerator::addChild(&cards, none);
        }
        ComponentGenerator::addChild(&s, cards);
        ComponentGenerator::addChild(&s, moreLink("openBrief_aboutmore_" + idOf(*featured), "See how it went on"));
        ComponentGenerator::addChild(&wrap, s);
    }

    // Who made this. Only the contact the footer already gives; anything
    // more about the maker waits on Roger.
    ui::Component foot = classed("aboutWho", "about-foot");
    ComponentGenerator::addChild(&foot, words("aboutWhoLabel", "Who made this.", "about-foot-label"));
    ComponentGenerator::addChild(&foot, words("aboutWhoText", "Questions or corrections:", "about-foot-text"));
    ui::Component mail = words("aboutWhoMail", "rogerfang28@gmail.com", "about-src");
    ComponentGenerator::addAttribute(&mail, "data-href", "mailto:rogerfang28@gmail.com");
    ComponentGenerator::addChild(&foot, mail);
    ComponentGenerator::addChild(&wrap, foot);
    ComponentGenerator::addChild(page, wrap);
}

// "Joined October 2026", from Unix seconds (UTC).
std::string joinedLine(long long joinedAt, const char* lead = "Joined ") {
    static const char* kMonths[] = {"January", "February", "March", "April", "May", "June", "July",
                                    "August", "September", "October", "November", "December"};
    const std::time_t t = static_cast<std::time_t>(joinedAt);
    std::tm parts{};
#ifdef _WIN32
    gmtime_s(&parts, &t);
#else
    gmtime_r(&t, &parts);
#endif
    return std::string(lead) + kMonths[parts.tm_mon] + " " + std::to_string(parts.tm_year + 1900);
}

// One number and what it counts, in a small panel.
ui::Component statTile(const std::string& id, int value, const std::string& label) {
    ui::Component tile = ComponentGenerator::createContainer(id, "", "", "", "", "", "", "");
    css(&tile, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)},
                {"background", "var(--panel)"}, {"border", "1px solid var(--line)"},
                {"border-radius", "var(--radius)"}, {"padding", spacing::Pad(3, 3)}, {"min-width", "0"}});
    ComponentGenerator::addChild(&tile, text(id + "Value", std::to_string(value),
        {{"color", "var(--text)"}, {"font-size", "22px"}, {"font-weight", "650"}, {"margin", "0"},
         {"line-height", "1.2"}}));
    ComponentGenerator::addChild(&tile, text(id + "Label", label,
        {{"color", "var(--text-3)"}, {"font-size", "12.5px"}, {"font-weight", "400"}, {"margin", "0"}}));
    return tile;
}

// A quiet outlined button, the size of the page's small controls.
ui::Component quietButton(const std::string& id, const std::string& label) {
    ui::Component b = ComponentGenerator::createButton(id, label, "", "", "", "", "", "", "text-sm");
    css(&b, {{"background", "transparent"}, {"border", "1px solid var(--line)"}, {"color", "var(--text-2)"},
             {"cursor", "pointer"}, {"align-self", "flex-start"}});
    return b;
}

// Your own profile's account controls: Change username (an inline form
// that says in place why a name was refused) and Delete account (a second,
// in-page step: the viewer cannot show a confirm() dialog).
ui::Component accountSection(const rendering_info::HomePageRenderingInfo& info) {
    const user_engagement::HomeView& view = info.home_view();
    const moderator_to_vr::Profile& p = info.profile();
    const std::string& panel = view.profile_panel();
    ui::Component s = classed("profileAccount", "settings-list");

    // One setting: a label, its value, and a quiet button to change it.
    auto setting = [&](const std::string& id, const std::string& label, const std::string& value, bool quietValue,
                       const std::string& buttonId, const std::string& buttonLabel) {
        ui::Component row = classed("setting" + id, "settings-row");
        ui::Component body = classed("setting" + id + "Body", "settings-body");
        ComponentGenerator::addChild(&body, words("setting" + id + "Label", label, "settings-label"));
        ComponentGenerator::addChild(&body, words("setting" + id + "Value", value,
                                                  quietValue ? "settings-value settings-quiet" : "settings-value"));
        ComponentGenerator::addChild(&row, body);
        if (!buttonId.empty()) ComponentGenerator::addChild(&row, quietButton(buttonId, buttonLabel));
        return row;
    };
    // An inline form under a setting: one box, Save, Cancel, the error, a hint.
    auto form = [&](const std::string& id, const std::string& placeholder, const std::string& value,
                    const std::string& hint) {
        ui::Component f = classed("profile" + id + "Form", "settings-form");
        ui::Component line = classed("profile" + id + "Line", "settings-form-line");
        ui::Component input = ComponentGenerator::createInput(
            "profile" + id + "Input", placeholder, "text", "", "", "", "", "", "create-input", value);
        ComponentGenerator::addChild(&line, input);
        ComponentGenerator::addChild(&line, bigButton("profile" + id + "Save", "Save", true));
        ComponentGenerator::addChild(&line, quietButton("profile" + id + "Cancel", "Cancel"));
        ComponentGenerator::addChild(&f, line);
        if (!view.profile_error().empty()) {
            ComponentGenerator::addChild(&f, words("profile" + id + "Error", view.profile_error(), "create-error"));
        }
        ComponentGenerator::addChild(&f, words("profile" + id + "Hint", hint, "create-hint"));
        return f;
    };

    if (panel == "delete") {
        ui::Component confirm = box("profileDeleteConfirmBox", {
            {"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(2)},
            {"background", "var(--panel)"}, {"border", "1px solid var(--open)"},
            {"border-radius", "var(--radius)"}, {"padding", spacing::Pad(4, 4)},
        });
        ComponentGenerator::addChild(&confirm, text("profileDeleteTitle", "Delete your account?",
            {{"color", "var(--text)"}, {"font-size", "15px"}, {"font-weight", "600"}, {"margin", "0"}}));
        ComponentGenerator::addChild(&confirm, text("profileDeleteExplain",
            "Your email, password, Google link, display name, saved place and AI chat history are erased, and "
            "you are signed out. You can't sign in to this account again. Your claims stay in their debates "
            "under your handle, because other people's arguments answer them, and your profile stays as a "
            "closed account with its record, so how your debates and matches went stays on the record. Nobody "
            "else can take your handle.",
            {{"color", "var(--text-2)"}, {"font-size", "13.5px"}, {"font-weight", "400"}, {"line-height", "1.55"},
             {"margin", "0"}}));
        ui::Component row = box("profileDeleteButtons", {
            {"display", "flex"}, {"flex-direction", "row"}, {"gap", spacing::Step(2)}, {"flex-wrap", "wrap"},
        });
        ui::Component yes = ComponentGenerator::createButton(
            "profileDeleteConfirm", "Delete my account", "", "", "", "text-white", "px-4 py-2", "rounded", "");
        css(&yes, {{"background", "var(--open)"}, {"color", "#fff"}, {"border", "none"}, {"cursor", "pointer"},
                   {"font-weight", "600"}});
        ComponentGenerator::addChild(&row, yes);
        ComponentGenerator::addChild(&row, quietButton("profileDeleteCancel", "Keep my account"));
        ComponentGenerator::addChild(&confirm, row);
        ComponentGenerator::addChild(&s, confirm);
        return s;
    }

    // Display name: the name on your claims, cards and profile.
    const bool ownName = !p.display_name().empty() && p.display_name() != p.username();
    if (panel == "displayname") {
        ComponentGenerator::addChild(&s, setting("DisplayName", "Display name", "", false, "", ""));
        ComponentGenerator::addChild(&s, form("DisplayName", "Your name",
            !view.profile_draft().empty() ? view.profile_draft() : ownName ? p.display_name() : std::string(),
            "Shown on your claims, cards and profile. Up to 40 characters; no one else may already go by it. "
            "Leave it empty to show your handle."));
    } else {
        ComponentGenerator::addChild(&s, setting("DisplayName", "Display name",
            ownName ? p.display_name() : "Not set, so your handle is shown", !ownName,
            "profileDisplayNameButton", "Change"));
    }

    // Handle: the username, in your profile's address. Changing it is the
    // old Change username.
    if (panel == "rename") {
        ComponentGenerator::addChild(&s, setting("Handle", "Handle", "", false, "", ""));
        ComponentGenerator::addChild(&s, form("Rename", "New handle",
            view.profile_draft().empty() ? p.username() : view.profile_draft(),
            "3 to 24 characters: letters, digits, and _ - . Your profile's address changes with it "
            "(/user/@your-handle), so old links to it stop working. You sign in with the new one."));
    } else {
        ComponentGenerator::addChild(&s, setting("Handle", "Handle", "@" + p.username(), false,
                                                 "profileRenameButton", "Change"));
    }

    // Email: only from a Google account, which proves it is yours.
    const bool googleOn = std::getenv("GOOGLE_CLIENT_ID") != nullptr;
    ComponentGenerator::addChild(&s, setting("Email", "Email",
        p.google_connected() || !p.email().empty() ? p.email() + (p.google_connected() ? "  (Google)" : "")
                                                   : "Not connected",
        !p.google_connected() && p.email().empty(), "", ""));
    if (!p.google_connected()) {
        ui::Component connect = classed("profileGoogleConnect", "settings-form");
        if (googleOn) {
            ComponentGenerator::addChild(&connect, ComponentGenerator::createContainer("googleConnectButton", "google-login"));
        } else {
            ui::Component note = classed("profileGoogleOffRow", "create-label-row");
            ComponentGenerator::addChild(&note, words("profileGoogleOff", "Connecting Google isn't set up on this server.", "create-hint"));
            ComponentGenerator::addChild(&connect, note);
        }
        if (panel == "google" && !view.profile_error().empty()) {
            ComponentGenerator::addChild(&connect, words("profileGoogleError", view.profile_error(), "create-error"));
        }
        ComponentGenerator::addChild(&connect, words("profileGoogleHint",
            "Add an email by connecting your Google account: Google confirms the address is yours, and it can't be "
            "on another DebateTool account. You can then also sign in with Google. Other email providers aren't "
            "supported yet.", "create-hint"));
        ComponentGenerator::addChild(&s, connect);
    } else if (panel == "connected") {
        ComponentGenerator::addChild(&s, words("profileGoogleDone",
            "Google connected. You can now sign in with it too.", "settings-done"));
    }

    // The rest: admin tools, and closing the account.
    ui::Component row = classed("profileAccountButtons", "settings-actions");
    if (info.viewer_is_admin()) {
        ComponentGenerator::addChild(&row, quietButton("profileImportButton", "Import debate"));
        ComponentGenerator::addChild(&row, quietButton("profileActivityButton", "Activity"));
    }
    ui::Component del = quietButton("profileDeleteButton", "Delete account");
    css(&del, {{"color", "var(--open)"}});
    ComponentGenerator::addChild(&row, del);
    ComponentGenerator::addChild(&s, row);
    return s;
}

// One list of short lines under a caption: the preview's errors, warnings.
ui::Component lineList(const std::string& id, const std::string& caption,
                       const google::protobuf::RepeatedPtrField<std::string>& lines, const char* color) {
    ui::Component list = box(id, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)}});
    ComponentGenerator::addChild(&list, text(id + "Caption", caption,
        {{"color", color}, {"font-size", "13px"}, {"font-weight", "600"}, {"margin", "0"}}));
    int n = 0;
    for (const std::string& line : lines) {
        ComponentGenerator::addChild(&list, text(id + "_" + std::to_string(n++), line,
            {{"color", "var(--text-2)"}, {"font-size", "13px"}, {"font-weight", "400"}, {"margin", "0"},
             {"line-height", "1.45"}, {"overflow-wrap", "anywhere"}}));
    }
    return list;
}

// An admin's "Import debate", in place of their profile: a box to paste a
// scenario file or an outline into (or fill from a file), Preview, and --
// once a preview has found no errors -- Publish.
void addImportView(ui::Component* page, const rendering_info::HomePageRenderingInfo& info) {
    const user_engagement::HomeView& view = info.home_view();
    const user_engagement::ImportPreview& preview = view.import_preview();

    ui::Component head = box("importHead", {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)}});
    ComponentGenerator::addChild(&head, text("importCaption", "Admin", kCaption));
    ComponentGenerator::addChild(&head, text("importTitle", "Import a debate",
        {{"color", "var(--text)"}, {"font-size", "26px"}, {"font-weight", "650"}, {"line-height", "1.25"},
         {"margin", "0"}}));
    ComponentGenerator::addChild(&head, text("importExplain",
        "Paste a scenario file (.pbtxt), or an outline with one claim per line: the first line is the root, "
        "then \"+ claim\" supports and \"- claim\" challenges the nearest line above it with less indentation. "
        "Fields are separated by |: claim | voice | source | \"quote\" | basis | note. "
        "Preview writes nothing. See docs/IMPORT_FORMAT.md.",
        kMuted));
    ComponentGenerator::addChild(page, head);

    ui::Component area = ComponentGenerator::createTextarea(
        "importText", "Root claim | Voice | https://source | \"quote\"\n  + A supporting claim | Voice\n"
        "    - A challenge to it | Voice | https://source | \"quote\" | EVIDENTIAL",
        "importText", 16);
    if (!view.import_text().empty()) {
        ComponentGenerator::addAttribute(&area, "defaultValue", view.import_text());
    }
    // The TextArea renders a "Choose file" control that loads a local file
    // into the box, as if it had been pasted.
    ComponentGenerator::addAttribute(&area, "data-file-picker", ".pbtxt,.txt,text/plain");
    ComponentGenerator::addAttribute(&area, "spellcheck", "false");
    css(&area, {{"font-family", "ui-monospace, SFMono-Regular, Menlo, Consolas, monospace"},
                {"font-size", "13px"}, {"line-height", "1.5"}, {"white-space", "pre"}, {"min-height", "18rem"}});
    ComponentGenerator::addChild(page, area);

    ui::Component row = box("importButtons", {
        {"display", "flex"}, {"flex-direction", "row"}, {"gap", spacing::Step(2)}, {"flex-wrap", "wrap"},
    });
    ComponentGenerator::addChild(&row, ComponentGenerator::createButton(
        "importPreviewButton", "Preview", "", "bg-blue-600", "hover:bg-blue-700", "text-white",
        "px-4 py-2", "rounded", ""));
    const bool publishable = preview.done() && preview.errors_size() == 0 && preview.claims() > 0 &&
                             !view.import_text().empty();
    if (publishable) {
        ui::Component publish = ComponentGenerator::createButton(
            "importPublishButton", "Publish", "", "", "", "text-white", "px-4 py-2", "rounded", "");
        css(&publish, {{"background", "var(--settled)"}, {"color", "#fff"}, {"border", "none"},
                       {"cursor", "pointer"}, {"font-weight", "600"}});
        ComponentGenerator::addChild(&row, publish);
    }
    ComponentGenerator::addChild(&row, quietButton("importCloseButton", "Close"));
    ComponentGenerator::addChild(page, row);

    if (!preview.publish_error().empty()) {
        ComponentGenerator::addChild(page, text("importPublishError", preview.publish_error(),
            {{"color", "var(--open)"}, {"font-size", "13.5px"}, {"font-weight", "500"}, {"margin", "0"},
             {"line-height", "1.5"}, {"overflow-wrap", "anywhere"}}));
    }
    if (!preview.done()) return;

    ui::Component result = section("importPreview", "Preview");
    css(&result, {{"background", "var(--panel)"}, {"border", "1px solid var(--line)"},
                  {"border-radius", "var(--radius)"}, {"padding", spacing::Pad(3, 4)}, {"gap", spacing::Step(2)}});
    const Rules line = {{"color", "var(--text-2)"}, {"font-size", "13.5px"}, {"font-weight", "400"},
                        {"margin", "0"}, {"line-height", "1.5"}, {"overflow-wrap", "anywhere"}};
    if (!preview.format().empty()) {
        ComponentGenerator::addChild(&result, text("importFormat",
            std::string("Format: ") + (preview.format() == "scenario" ? "scenario file" : "outline"), line));
    }
    if (!preview.root().empty()) {
        ComponentGenerator::addChild(&result, text("importRoot", "Root claim: \"" + truncate(preview.root(), 300) + "\"",
            {{"color", "var(--text)"}, {"font-size", "14px"}, {"font-weight", "500"}, {"margin", "0"},
             {"line-height", "1.5"}, {"overflow-wrap", "anywhere"}}));
    }
    if (preview.claims() > 0) {
        ComponentGenerator::addChild(&result, text("importCounts",
            count(preview.claims(), "claim", "claims") + " (the root, " +
                count(preview.supports(), "support", "supports") + ", " +
                count(preview.challenges(), "challenge", "challenges") + ")", line));
    }
    if (preview.voices_size() > 0) {
        std::string voices;
        for (const std::string& v : preview.voices()) {
            const bool isNew = std::find(preview.new_voices().begin(), preview.new_voices().end(), v) !=
                               preview.new_voices().end();
            voices += (voices.empty() ? "" : ", ") + v + (isNew ? " (new)" : "");
        }
        ComponentGenerator::addChild(&result, text("importVoices", "Voices: " + voices, line));
        ComponentGenerator::addChild(&result, text("importNewVoices",
            preview.new_voices_size() == 0
                ? "Every voice already exists; no accounts will be created."
                : preview.new_voices_size() == 1
                      ? std::string("1 new voice will be created, as an account that never signs in.")
                      : count(preview.new_voices_size(), "new voice", "new voices") +
                            " will be created, as accounts that never sign in.",
            kMuted));
    } else if (preview.claims() > 0) {
        ComponentGenerator::addChild(&result, text("importVoices", "Voices: none named; every claim is yours.", line));
    }
    if (preview.errors_size() > 0) {
        ComponentGenerator::addChild(&result, lineList("importErrors",
            count(preview.errors_size(), "error", "errors") + ": fix these and preview again. Nothing was written.",
            preview.errors(), "var(--open)"));
    }
    if (preview.warnings_size() > 0) {
        ComponentGenerator::addChild(&result, lineList("importWarnings",
            count(preview.warnings_size(), "warning", "warnings"), preview.warnings(), "var(--text-2)"));
    }
    if (publishable) {
        ComponentGenerator::addChild(&result, text("importReady",
            "No errors. Publish builds this debate as you and opens it.", kMuted));
    }
    ComponentGenerator::addChild(page, result);
}

// ---- The admin's activity log ----------------------------------------------

// "Oct 29" and, with the time, "Oct 29, 14:03 UTC", from Unix ms.
std::string utcDate(long long ms, bool withTime) {
    static const char* kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const std::time_t t = static_cast<std::time_t>(ms / 1000);
    std::tm parts{};
#ifdef _WIN32
    gmtime_s(&parts, &t);
#else
    gmtime_r(&t, &parts);
#endif
    std::string out = std::string(kMonths[parts.tm_mon]) + " " + std::to_string(parts.tm_mday);
    if (withTime) {
        char hm[8];
        std::snprintf(hm, sizeof(hm), "%02d:%02d", parts.tm_hour, parts.tm_min);
        out += std::string(", ") + hm + " UTC";
    }
    return out;
}

// What one entry says the person did, in words.
std::string activityVerb(const moderator_to_vr::ActivityEntry& e) {
    const std::string& k = e.kind();
    const std::string& d = e.detail();
    if (k == "visit") return d == "first visit" ? "arrived for the first time" : "visited";
    if (k == "sign_in") return "signed in" + (d.empty() ? std::string() : " with " + d);
    if (k == "sign_up") return "created an account" + (d.empty() ? std::string() : " with " + d);
    if (k == "sign_out") return "signed out";
    if (k == "open_debate") {
        return d == "brief" ? "opened a debate on its Brief" : d == "card" ? "opened a debate" : d == "answer" ? "opened a challenge to answer"
                                                                             : "opened a debate";
    }
    if (k == "brief") return "opened the Brief";
    if (k == "chat") return d.empty() ? "asked the AI chat" : "asked the AI chat (" + d + ")";
    if (k == "import") return "imported a debate" + (d.empty() ? std::string() : " (" + d + ")");
    if (k == "rename") return d.empty() ? "changed their username" : "changed their username from " + d;
    if (k == "delete_account") return "deleted their account";
    if (k == "new_debate") return "started a debate";
    if (k == "support") return "supported";
    if (k == "challenge") return "challenged";
    if (k == "agree") return "agreed with";
    if (k == "withdraw") return "withdrew agreement with";
    if (k == "concede") return "conceded";
    if (k == "delete") return "deleted a claim";
    return k;
}

// One period's numbers: who came, and what they did.
ui::Component activitySummary(const std::string& id, const std::string& caption,
                              const moderator_to_vr::ActivitySummary& s) {
    ui::Component sec = section(id, caption);
    ui::Component grid = box(id + "Grid", {
        {"display", "grid"}, {"grid-template-columns", "repeat(auto-fill, minmax(7.5rem, 1fr))"}, {"gap", spacing::Step(2)},
    });
    ComponentGenerator::addChild(&grid, statTile(id + "Visitors", s.visitors(), s.visitors() == 1 ? "visitor" : "visitors"));
    ComponentGenerator::addChild(&grid, statTile(id + "Members", s.members(),
        s.members() == 1 ? "member active" : "members active"));
    ComponentGenerator::addChild(&grid, statTile(id + "SignIns", s.sign_ins(), s.sign_ins() == 1 ? "sign-in" : "sign-ins"));
    ComponentGenerator::addChild(&grid, statTile(id + "NewAccounts", s.new_accounts(),
        s.new_accounts() == 1 ? "new account" : "new accounts"));
    ComponentGenerator::addChild(&grid, statTile(id + "Actions", s.actions(),
        s.actions() == 1 ? "debate action" : "debate actions"));
    ComponentGenerator::addChild(&grid, statTile(id + "Opened", s.debates_opened(),
        s.debates_opened() == 1 ? "debate opened" : "debates opened"));
    ComponentGenerator::addChild(&sec, grid);
    ComponentGenerator::addChild(&sec, text(id + "Breakdown",
        "Actions include " + count(s.agrees(), "agree", "agrees") + ", " +
            count(s.challenges(), "challenge", "challenges") + " and " + count(s.claims(), "new claim", "new claims") +
            " (supports and new debates).",
        kMuted));
    return sec;
}

// The last 14 days, one row each, as a small grid table.
ui::Component activityDays(const moderator_to_vr::ActivityReport& r) {
    ui::Component sec = section("activityDays", "Last 14 days (UTC)");
    ui::Component table = box("activityDaysTable", {
        {"display", "grid"}, {"grid-template-columns", "minmax(3.4rem, 1.2fr) repeat(5, minmax(0, 1fr))"},
        {"column-gap", "0"}, {"row-gap", "0"}, {"background", "var(--panel)"},
        {"border", "1px solid var(--line)"}, {"border-radius", "var(--radius)"}, {"padding", spacing::Pad(2, 2)},
        {"font-variant-numeric", "tabular-nums"},
    });
    const Rules head = {{"color", "var(--text-3)"}, {"font-size", "11px"}, {"font-weight", "600"}, {"margin", "0"},
                        {"padding", spacing::Pad(1, 0, 1, 0)}, {"border-bottom", "1px solid var(--line)"}, {"line-height", "1.3"}};
    const Rules cell = {{"color", "var(--text-2)"}, {"font-size", "13px"}, {"font-weight", "400"}, {"margin", "0"},
                        {"padding", spacing::Pad(1, 0)}, {"border-bottom", "1px solid var(--line)"}};
    // No column gap, so each row's rule runs unbroken; the numbers keep
    // their distance with padding instead.
    auto right = [](Rules rules) {
        rules.push_back({"text-align", "right"});
        for (auto& rule : rules) {
            if (rule.first == "padding") rule.second = rule.second == "5px 0" ? "5px 0 5px 0.3rem" : "4px 0 6px 0.3rem";
        }
        return rules;
    };
    const char* heads[] = {"Day", "Visitors", "Members", "Sign-ins", "New accts", "Actions"};
    for (int i = 0; i < 6; ++i) {
        ComponentGenerator::addChild(&table, text("activityDaysHead" + std::to_string(i), heads[i],
                                                  i == 0 ? head : right(head)));
    }
    const long long nowMs = r.generated_at_ms();
    int n = 0;
    for (const auto& d : r.days()) {
        const std::string id = "activityDay" + std::to_string(n);
        // Newest first: "Today", then "Oct 28" and back.
        const std::string label = n == 0 ? std::string("Today")
                                         : utcDate(nowMs - static_cast<long long>(n) * 86400000LL, false);
        Rules first = cell;
        Rules nums = right(cell);
        if (n == r.days_size() - 1) {
            first.push_back({"border-bottom", "none"});
            nums.push_back({"border-bottom", "none"});
        }
        const bool quiet = d.visitors() + d.members() + d.sign_ins() + d.new_accounts() + d.actions() == 0;
        if (quiet) nums.push_back({"color", "var(--text-3)"});
        ComponentGenerator::addChild(&table, text(id + "Date", label, first));
        ComponentGenerator::addChild(&table, text(id + "Visitors", std::to_string(d.visitors()), nums));
        ComponentGenerator::addChild(&table, text(id + "Members", std::to_string(d.members()), nums));
        ComponentGenerator::addChild(&table, text(id + "SignIns", std::to_string(d.sign_ins()), nums));
        ComponentGenerator::addChild(&table, text(id + "NewAccounts", std::to_string(d.new_accounts()), nums));
        ComponentGenerator::addChild(&table, text(id + "Actions", std::to_string(d.actions()), nums));
        ++n;
    }
    ComponentGenerator::addChild(&sec, table);
    return sec;
}

// The admin's Activity view, in place of their profile: the last day and
// week in numbers, the last 14 days, the most opened debates, and what
// happened most recently, with a filter for members or visitors.
void addActivityView(ui::Component* page, const moderator_to_vr::ActivityReport& r) {
    const long long nowMs = r.generated_at_ms();
    const long long now = nowMs / 1000;

    ui::Component head = box("activityHead", {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)}});
    ComponentGenerator::addChild(&head, text("activityCaption", "Admin", kCaption));
    ComponentGenerator::addChild(&head, text("activityTitle", "Activity",
        {{"color", "var(--text)"}, {"font-size", "26px"}, {"font-weight", "650"}, {"line-height", "1.25"},
         {"margin", "0"}}));
    ComponentGenerator::addChild(&head, text("activityExplain",
        "Visits, sign-ins and actions in debates, by username or visitor name and time. Kept 90 days, "
        "seen only by admins. No IP addresses are stored. As of " + utcDate(nowMs, true) + ".",
        kMuted));
    ui::Component buttons = box("activityButtons", {
        {"display", "flex"}, {"flex-direction", "row"}, {"gap", spacing::Step(2)}, {"flex-wrap", "wrap"},
    });
    ComponentGenerator::addChild(&buttons, quietButton("activityFilter_" + r.filter() + "_refresh", "Refresh"));
    ComponentGenerator::addChild(&buttons, quietButton("activityCloseButton", "Back to profile"));
    ComponentGenerator::addChild(&head, buttons);
    ComponentGenerator::addChild(page, head);

    // Feedback from the form, newest first; open items before done ones'
    // greyed rows. What people typed is shown as plain text, never HTML.
    {
        int open = 0;
        for (const auto& f : r.feedback()) open += !f.done();
        ui::Component fb = section("activityFeedback",
            "Feedback" + (r.feedback_size() > 0 ? " (" + std::to_string(open) + " open)" : std::string()));
        for (int pass = 0; pass < 2; ++pass) {
            for (const auto& f : r.feedback()) {
                if (f.done() != (pass == 1)) continue;
                const std::string id = std::to_string(f.id());
                ui::Component row = box("feedbackRow" + id, {
                    {"padding", "8px 2px"}, {"border-bottom", "1px solid var(--line)"},
                    {"display", "flex"}, {"flex-direction", "column"}, {"gap", "0.25rem"},
                    {"opacity", f.done() ? "0.55" : "1"},
                });
                ui::Component line = box("feedbackLine" + id, {
                    {"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"}, {"align-items", "baseline"},
                    {"column-gap", spacing::Step(2)}, {"row-gap", "0.1rem"},
                });
                const std::string who = f.member() && !f.username().empty() ? f.username() : "A visitor";
                ComponentGenerator::addChild(&line, text("feedbackWho" + id, who,
                    {{"font-size", "13.5px"}, {"font-weight", "600"}, {"margin", "0"}, {"overflow-wrap", "anywhere"}}));
                std::string meta = f.page();
                if (!f.theme().empty()) meta += kMiddot + f.theme();
                if (f.width() > 0) meta += kMiddot + std::to_string(f.width()) + "px wide";
                ComponentGenerator::addChild(&line, text("feedbackWhere" + id, meta,
                    {{"color", "var(--text-3)"}, {"font-size", "12px"}, {"margin", "0"}}));
                ComponentGenerator::addChild(&line, text("feedbackWhen" + id,
                    ago(f.at_ms() / 1000, now) + kMiddot + utcDate(f.at_ms(), true),
                    {{"color", "var(--text-3)"}, {"font-size", "12px"}, {"margin", "0"},
                     {"margin-left", "auto"}, {"white-space", "nowrap"}}));
                ComponentGenerator::addChild(&row, line);
                ComponentGenerator::addChild(&row, text("feedbackText" + id, f.text(),
                    {{"color", "var(--text)"}, {"font-size", "14px"}, {"margin", "0"}, {"line-height", "1.5"},
                     {"white-space", "pre-wrap"}, {"overflow-wrap", "anywhere"}}));
                if (!f.email().empty()) {
                    ComponentGenerator::addChild(&row, text("feedbackEmail" + id, "Reply to: " + f.email(),
                        {{"color", "var(--text-2)"}, {"font-size", "12.5px"}, {"margin", "0"},
                         {"overflow-wrap", "anywhere"}}));
                }
                ComponentGenerator::addChild(&row, quietButton("feedbackDone_" + id, f.done() ? "Reopen" : "Mark done"));
                ComponentGenerator::addChild(&fb, row);
            }
        }
        if (r.feedback_size() == 0) {
            ComponentGenerator::addChild(&fb, text("feedbackEmpty", "No feedback yet.", kMuted));
        }
        ComponentGenerator::addChild(page, fb);
    }

    ComponentGenerator::addChild(page, activitySummary("activityDay", "Last 24 hours", r.last_day()));
    ComponentGenerator::addChild(page, activitySummary("activityWeek", "Last 7 days", r.last_week()));
    ComponentGenerator::addChild(page, activityDays(r));

    ui::Component top = section("activityTop", "Most opened, last 7 days");
    int n = 0;
    for (const auto& t : r.top_debates()) {
        const std::string id = std::to_string(n++);
        ui::Component row = box("activityTopRow" + id, {
            {"display", "flex"}, {"flex-direction", "row"}, {"align-items", "baseline"}, {"gap", spacing::Step(3)},
            {"padding", "7px 2px"}, {"border-bottom", "1px solid var(--line)"},
        });
        ui::Component link = linkButton("openBrief_activityTop" + id + "_" + std::to_string(t.debate_id()),
                                        t.title().empty() ? "(deleted debate)" : truncate(t.title(), 140));
        css(&link, {{"flex", "1 1 auto"}, {"min-width", "0"}, {"text-align", "left"}, {"justify-content", "flex-start"},
                    {"font-size", "14px"}, {"white-space", "normal"},
                    {"color", "var(--text)"}, {"line-height", "1.4"}});
        ComponentGenerator::addChild(&row, link);
        ComponentGenerator::addChild(&row, text("activityTopCount" + id,
            count(t.opens(), "open", "opens") + kMiddot + count(t.people(), "person", "people"),
            {{"color", "var(--text-3)"}, {"font-size", "12.5px"}, {"font-weight", "400"}, {"margin", "0"},
             {"white-space", "nowrap"}, {"flex", "0 0 auto"}}));
        ComponentGenerator::addChild(&top, row);
    }
    if (n == 0) ComponentGenerator::addChild(&top, text("activityTopEmpty", "No debates opened yet.", kMuted));
    ComponentGenerator::addChild(page, top);

    ui::Component recent = section("activityRecent", "Recent activity");
    ui::Component filters = box("activityFilters", {
        {"display", "flex"}, {"flex-direction", "row"}, {"gap", spacing::Step(2)}, {"flex-wrap", "wrap"},
        {"margin", spacing::Pad(1, 0, 1, 0)},
    });
    for (const auto& [value, label] : std::vector<std::pair<std::string, std::string>>{
             {"all", "Everyone"}, {"members", "Members"}, {"visitors", "Visitors"}}) {
        ComponentGenerator::addChild(&filters, pill("activityFilter_" + value, label, r.filter() == value));
    }
    ComponentGenerator::addChild(&recent, filters);

    n = 0;
    for (const auto& e : r.recent()) {
        const std::string id = std::to_string(n++);
        ui::Component row = box("activityRow" + id, {
            {"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)},
            {"padding", "8px 2px"}, {"border-bottom", "1px solid var(--line)"},
        });
        ui::Component line = box("activityRowLine" + id, {
            {"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"}, {"align-items", "baseline"},
            {"column-gap", spacing::Step(2)}, {"row-gap", "0.1rem"},
        });
        const Rules whoRules = {{"font-size", "13.5px"}, {"font-weight", "600"}, {"margin", "0"},
                                {"overflow-wrap", "anywhere"}};
        if (e.member() && e.user_id() > 0 && !username_policy::IsDeletedName(e.username())) {
            ui::Component who = linkButton("openProfile_activity" + id + "_" + std::to_string(e.user_id()),
                                           e.username());
            css(&who, whoRules);
            ComponentGenerator::addChild(&line, who);
        } else {
            Rules visitor = whoRules;
            visitor.push_back({"color", "var(--text-3)"});
            ComponentGenerator::addChild(&line, text("activityWho" + id,
                e.username().empty() ? "(unknown)" : e.username(), visitor));
        }
        ComponentGenerator::addChild(&line, text("activityWhat" + id, activityVerb(e),
            {{"color", "var(--text-2)"}, {"font-size", "13.5px"}, {"font-weight", "400"}, {"margin", "0"}}));
        ComponentGenerator::addChild(&line, text("activityWhen" + id,
            ago(e.at_ms() / 1000, now) + kMiddot + utcDate(e.at_ms(), true),
            {{"color", "var(--text-3)"}, {"font-size", "12px"}, {"font-weight", "400"}, {"margin", "0"},
             {"margin-left", "auto"}, {"white-space", "nowrap"}}));
        ComponentGenerator::addChild(&row, line);

        if (!e.claim_text().empty()) {
            ComponentGenerator::addChild(&row, text("activityClaim" + id, "\"" + truncate(e.claim_text(), 160) + "\"",
                {{"color", "var(--text-2)"}, {"font-size", "13px"}, {"font-weight", "400"}, {"margin", "0"},
                 {"font-style", "italic"}, {"line-height", "1.45"}, {"overflow-wrap", "anywhere"}}));
        }
        if (e.debate_id() > 0) {
            ui::Component where = linkButton("openBrief_activity" + id + "_" + std::to_string(e.debate_id()),
                "in " + (e.debate_title().empty() ? std::string("a deleted debate") : truncate(e.debate_title(), 110)));
            css(&where, {{"font-size", "12.5px"}, {"text-align", "left"}, {"line-height", "1.4"},
                         {"color", "var(--text-3)"}, {"white-space", "normal"}, {"justify-content", "flex-start"},
                         {"max-width", "100%"}});
            ComponentGenerator::addChild(&row, where);
        }
        ComponentGenerator::addChild(&recent, row);
    }
    if (n == 0) {
        ComponentGenerator::addChild(&recent, text("activityRecentEmpty",
            r.filter() == "visitors" ? "No visitor activity yet." : r.filter() == "members" ? "No member activity yet."
                                                                                            : "Nothing yet.",
            kMuted));
    } else if (n >= 100) {
        ComponentGenerator::addChild(&recent, text("activityRecentMore", "The newest 100 are shown.", kMuted));
    }
    ComponentGenerator::addChild(page, recent);
}

// A person's profile, in place of the tab: who they are, what they have
// done across every debate, and the debates themselves.
// Drawn with the New debate page's pieces (below).
ui::Component wipTag(const std::string& id);
ui::Component sumRow(const std::string& id, const std::string& what, const std::string& value);

void addProfile(ui::Component* page, const std::vector<const Topic*>& topics,
                const rendering_info::HomePageRenderingInfo& info, long long now) {
    const moderator_to_vr::Profile& p = info.profile();
    if (p.own() && info.viewer_is_admin() && info.home_view().import_open()) {
        addImportView(page, info);
        return;
    }
    if (p.own() && info.viewer_is_admin() && info.home_view().activity_open() && info.has_activity()) {
        addActivityView(page, info.activity());
        return;
    }
    if (p.kind() != "member" && p.kind() != "voice" && p.kind() != "site" && p.kind() != "closed") {
        ComponentGenerator::addChild(page, text("profileUnavailable",
            p.kind() == "deleted" ? "This account was deleted." : "There is no profile here.", kMuted));
        ComponentGenerator::addChild(page, linkButton("homeTab_home_profile", "Back to the home page"));
        return;
    }
    // The AI's account ("site") is drawn like a quoted person: no challenge.
    const bool site = p.kind() == "site";
    const bool voice = p.kind() == "voice" || site;
    // Closed by its owner: the same record, read-only, with nothing to press.
    const bool closed = p.kind() == "closed";
    const bool duels = site_switches::DuelsOn();
    const user_engagement::HomeView& view = info.home_view();
    // The name they show; members also have a handle (their username).
    const std::string name = p.display_name().empty() ? p.username() : p.display_name();
    const std::string theyName = p.own() ? "you" : voice ? "them" : name;
    const std::string pid = std::to_string(p.user_id());

    // Their debates: hidden ones (SiteSwitches.h) only on your own profile.
    std::map<int, const Topic*> byId;
    for (const Topic* t : topics) byId[t->debate_root_claim_id()] = t;
    auto shown = [&](int debateId) {
        const auto it = byId.find(debateId);
        if (it == byId.end()) return static_cast<const Topic*>(nullptr);
        return p.own() || !site_switches::Hidden(debateId) ? it->second : static_cast<const Topic*>(nullptr);
    };
    std::vector<const Topic*> theirs;
    std::map<int, moderator_to_vr::ProfileRole> roles;
    for (const auto& r : p.roles()) roles[r.debate_id()] = r;
    for (const int id : p.debate_ids()) {
        if (const Topic* t = shown(id)) theirs.push_back(t);
    }
    sortByMoved(theirs);
    std::vector<const moderator_to_vr::ProfileWaiting*> waiting;
    for (const auto& w : p.waiting()) {
        if (shown(w.debate_id()) != nullptr) waiting.push_back(&w);
    }
    int played = 0;
    for (const auto& m : p.matches()) {
        if (m.phase() != debate::DuelState::WAITING) ++played;
    }

    ui::Component wrap = classed("profileWrap", "prof-wrap");
    ComponentGenerator::addChild(&wrap, goButton("exploreMode_people_back", "\xE2\x86\x90 All people"));

    // ---- The header: avatar, name, when they joined, and what you can do.
    ui::Component head = classed("profileHead", "prof-head");
    ComponentGenerator::addChild(&head, avatar("profileAvatar", name, p.user_id(), "lg"));
    ui::Component who = classed("profileWho", "prof-who");
    ui::Component nameRow = classed("profileNameRow", "person-name-row");
    ComponentGenerator::addChild(&nameRow, words("profileName", name, "prof-name"));
    if (voice) ComponentGenerator::addChild(&nameRow, statusPill("profileTag", site ? "Site account" : "Quoted, not a member", "quiet"));
    if (closed) ComponentGenerator::addChild(&nameRow, statusPill("profileTag", "Account closed", "quiet"));
    ComponentGenerator::addChild(&who, nameRow);
    ComponentGenerator::addChild(&who, words("profileSince",
        site ? std::string("The AI's drafted claims are posted under this name")
        : voice ? "Quoted person" + std::string(kMiddot) + "not a member of this site"
              : "@" + p.username() + std::string(kMiddot) + (p.joined_at() > 0 ? joinedLine(p.joined_at()) : "Early member") +
                    (closed && p.closed_at() > 0 ? std::string(kMiddot) + joinedLine(p.closed_at(), "Closed ") : std::string()),
        "prof-meta"));
    ComponentGenerator::addChild(&head, who);
    ui::Component acts = classed("profileActs", "hub-buttons");
    if (!voice && !closed && !p.own() && duels) {
        // A guest's press opens the sign-in modal first (a pending action).
        ComponentGenerator::addChild(&acts, bigButton("challengeUser_" + pid, "Challenge " + name + " to a 1v1", true));
    }
    ui::Component copy = words("profileCopyLink", "", "prof-copy");
    ComponentGenerator::addAttribute(&copy, "data-copy-path", ProfilePath(p.user_id(), p.username(), p.kind()));
    ComponentGenerator::addAttribute(&copy, "data-copy-label", "Copy profile link");
    ComponentGenerator::addChild(&acts, copy);
    ComponentGenerator::addChild(&head, acts);
    ComponentGenerator::addChild(&wrap, head);

    if (closed) {
        ui::Component notice = classed("profileClosedNotice", "prof-notice");
        ComponentGenerator::addChild(&notice, words("profileClosedTitle", "This account was closed.", "prof-notice-title"));
        ComponentGenerator::addChild(&notice, words("profileClosedText",
            "Its claims stay in their debates under this handle, and its record stays here, so how its debates "
            "and matches went is still on the record. Nobody can sign in to it or take its handle.", "create-hint"));
        ComponentGenerator::addChild(&wrap, notice);
    }
    if (voice && !site) {
        ui::Component notice = classed("profileVoiceNotice", "prof-notice");
        ComponentGenerator::addChild(&notice, words("profileVoiceNoticeTitle", "This person has not joined.", "prof-notice-title"));
        ComponentGenerator::addChild(&notice, words("profileVoiceNoticeText",
            "Their claims here were entered by members, quoting them. Nothing else is written in their name, "
            "so they can't be challenged to a match.", "create-hint"));
        ui::Component claimRow = classed("profileClaimRow", "create-label-row");
        ComponentGenerator::addChild(&claimRow, words("profileClaimText",
            "If this is you, you'll be able to claim this page to reply or correct a quote.", "create-hint"));
        ComponentGenerator::addChild(&claimRow, wipTag("profileClaimWip"));
        ComponentGenerator::addChild(&notice, claimRow);
        ComponentGenerator::addChild(&wrap, notice);
    }

    // ---- The numbers: counts from the debates' own records, nothing scored.
    ui::Component stats = classed("profileStats", "prof-stats");
    auto stat = [&](const std::string& id, int value, const std::string& label, bool warn) {
        ui::Component tile = classed("profileStat" + id, "prof-stat");
        ComponentGenerator::addChild(&tile, words("profileStat" + id + "Value", std::to_string(value),
                                                  std::string("prof-stat-n") + (warn && value > 0 ? " prof-stat-warn" : "")));
        ComponentGenerator::addChild(&tile, words("profileStat" + id + "Label", label, "prof-stat-l"));
        ComponentGenerator::addChild(&stats, tile);
    };
    stat("Debates", static_cast<int>(theirs.size()), site ? "Debates drafted" : voice ? "Debates quoted in" : "Debates taken part in", false);
    stat("Claims", p.claims(), site ? "Claims posted" : voice ? "Claims in their name" : "Claims made", false);
    if (!voice) stat("Challenges", p.challenges(), "Challenges raised", false);
    stat("Open", static_cast<int>(waiting.size()),
         voice ? "Challenges not answered" : "Waiting on " + theyName + " now", true);
    if (!voice) stat("GaveUp", p.concessions() + p.agreements(), "Points given up or agreed", false);
    if (!voice && duels) stat("Matches", played, "1v1 matches played", false);
    ComponentGenerator::addChild(&wrap, stats);

    // ---- Tabs and the list, with the side column beside them.
    std::string tab = view.profile_tab();
    if (tab == "matches" && (voice || !duels)) tab = "";
    if (tab == "settings" && !p.own()) tab = "";
    ui::Component cols = classed("profileCols", "prof-cols");
    ui::Component mainCol = classed("profileMain", "prof-main");
    ui::Component tabs = classed("profileTabs", "prof-tabs");
    auto tabButton = [&](const std::string& key, const std::string& label) {
        const bool on = tab == (key == "debates" ? "" : key);
        ui::Component b = ComponentGenerator::createButton("profileTab_" + key, label, "", "", "", "", "", "",
                                                           on ? "prof-tab prof-tab-on" : "prof-tab");
        css(&b, {{"background", "transparent"}, {"border", "none"}, {"border-radius", "0"},
                 {"border-bottom", on ? "2px solid var(--accent)" : "2px solid transparent"},
                 {"color", on ? "var(--text)" : "var(--text-2)"}, {"padding", spacing::Pad(0, 0, 2, 0)},
                 {"font-size", "15px"}, {"font-weight", "600"}, {"height", "auto"}, {"margin-bottom", "-1px"}});
        ComponentGenerator::addChild(&tabs, b);
    };
    tabButton("debates", "Debates");
    if (!voice && duels) tabButton("matches", "1v1 matches");
    tabButton("waiting", p.own() ? "Waiting on you" : "Waiting on " + theyName);
    if (p.own()) tabButton("settings", "Settings");
    ComponentGenerator::addChild(&mainCol, tabs);

    ui::Component list = classed("profileList", "prof-list");
    auto card = [&](const std::string& id, bool clickable, bool turn, const std::string& title,
                    const std::vector<ui::Component>& pills, const std::string& details, ui::Component action) {
        ui::Component c = itemCard(id, clickable, turn, title, nullptr, "", action);
        // The pills, then the words, on the card's second line.
        ui::Component* line = c.mutable_children(0)->mutable_children(1);
        line->clear_children();
        for (const auto& pill : pills) ComponentGenerator::addChild(line, pill);
        if (!details.empty()) ComponentGenerator::addChild(line, words(id + "Details", details, "hub-item-details"));
        ComponentGenerator::addChild(&list, c);
    };
    auto empty = [&](const std::string& id, const std::string& message) {
        ComponentGenerator::addChild(&list, words(id, message, "hub-empty"));
    };

    if (tab == "settings") {
        ComponentGenerator::addChild(&list, accountSection(info));
    } else if (tab == "matches") {
        for (const auto& m : p.matches()) {
            const std::string id = std::to_string(m.debate_id());
            std::vector<ui::Component> pills;
            pills.push_back(statusPill("profileMatchSide_" + id, m.defending() ? "Defending" : "Attacking", "accent"));
            pills.push_back(m.phase() == debate::DuelState::ACTIVE ? statusPill("profileMatchState_" + id, "In progress", "open")
                            : m.phase() == debate::DuelState::OVER ? statusPill("profileMatchState_" + id, "Ended", "quiet")
                                                                    : statusPill("profileMatchState_" + id, "Waiting", "quiet"));
            const std::string title = (m.opponent().empty() ? std::string("1v1: ") : "1v1 vs " + m.opponent() + ": ") +
                                      "\xE2\x80\x9C" + truncate(m.claim(), 150) + "\xE2\x80\x9D";
            card("openBrief_profilematch_" + id, true, false, title, pills, m.line(), goWord("profileMatchGo_" + id, "Open"));
        }
        if (p.matches_size() == 0) empty("profileMatchesEmpty", p.own() ? "You haven't played a 1v1 match yet." : name + " hasn't played a 1v1 match yet.");
    } else if (tab == "waiting") {
        for (const auto* w : waiting) {
            const std::string id = std::to_string(w->debate_id()) + "_" + std::to_string(w->claim_id());
            const Topic* t = shown(w->debate_id());
            const std::string in = "In \xE2\x80\x9C" + truncate(nameOf(*t).empty() ? titleOf(*t) : nameOf(*t), 120) + "\xE2\x80\x9D";
            const std::string title = "\xE2\x80\x9C" + truncate(w->text(), 220) + "\xE2\x80\x9D";
            if (p.own()) {
                card("profileWaiting_" + id, false, true, title, {}, in, goButton("answerChallenge_" + id, "Answer"));
            } else {
                card("openFocus_profile_" + id, true, true, title, {}, in, goWord("profileWaitingGo_" + id, "See it"));
            }
        }
        if (waiting.empty()) empty("profileWaitingEmpty", p.own() ? "Nothing is waiting on you." : "Nothing is waiting on " + theyName + ".");
    } else {
        for (const Topic* t : theirs) {
            const std::string id = idOf(*t);
            const auto r = roles.find(t->debate_root_claim_id());
            const std::string role = r == roles.end() ? "part" : r->second.role();
            const int owed = r == roles.end() ? 0 : r->second.waiting();
            std::vector<ui::Component> pills;
            pills.push_back(statusPill("profileRole_" + id,
                role == "main" ? "Holds the main claim" : role == "started" ? "Started it"
                : site ? "Drafted" : voice ? "Quoted" : "Took part",
                "accent"));
            pills.push_back(debatePill("profilePill_" + id, *t));
            std::string details;
            if (owed > 0) details = std::to_string(owed) + " waiting on " + theyName + std::string(kMiddot);
            details += count(t->claim_count(), "claim", "claims");
            const std::string moved = ago(t->last_moved_at(), now);
            if (!moved.empty()) details += std::string(kMiddot) + "moved " + moved;
            card("openBrief_profile_" + id, true, false, truncate(nameOf(*t).empty() ? titleOf(*t) : nameOf(*t), 160),
                 pills, details, goWord("profileGo_" + id, "Open"));
        }
        if (theirs.empty()) empty("profileDebatesEmpty", "No debates yet.");
    }
    ComponentGenerator::addChild(&mainCol, list);
    ComponentGenerator::addChild(&cols, mainCol);

    // ---- The side: how their matches ended, in plain counts; Topics, WIP.
    ui::Component side = classed("profileSide", "prof-side");
    if (!voice && duels) {
        ui::Component block = classed("profileEndings", "prof-block");
        ComponentGenerator::addChild(&block, words("profileEndingsHeading",
            p.own() ? "How your matches ended" : "How their matches ended", "create-h2"));
        std::vector<std::pair<std::string, int>> rows;
        auto bump = [&](const std::string& what) {
            for (auto& r : rows) {
                if (r.first == what) { ++r.second; return; }
            }
            rows.emplace_back(what, 1);
        };
        const std::string they = p.own() ? "You" : "They";
        for (const auto& m : p.matches()) {
            if (m.phase() == debate::DuelState::WAITING) { bump("Waiting for an opponent"); continue; }
            if (m.phase() != debate::DuelState::OVER) { bump("In progress"); continue; }
            const std::string by = m.ended_by_them() ? they : std::string("The opponent");
            switch (m.ending()) {
                case debate::DuelState::MAIN_CLAIM_CONCEDED: bump(by + " conceded the main claim"); break;
                case debate::DuelState::NO_FURTHER_CHALLENGE: bump(by + " had no further challenge"); break;
                case debate::DuelState::DID_NOT_ANSWER: bump(by + " ran out of time"); break;
                case debate::DuelState::DEBATE_CONCEDED: bump(by + " conceded the debate"); break;
                case debate::DuelState::TURN_LIMIT: bump("Turn limit reached, no result"); break;
                default: bump("Ended"); break;
            }
        }
        ui::Component bars = classed("profileEndingsList", "create-panel create-sum-list");
        int n = 0;
        for (const auto& r : rows) {
            ComponentGenerator::addChild(&bars, sumRow("ending" + std::to_string(n++), r.first, std::to_string(r.second)));
        }
        if (rows.empty()) ComponentGenerator::addChild(&bars, words("profileEndingsEmpty", "No matches yet.", "create-hint"));
        ComponentGenerator::addChild(&block, bars);
        ComponentGenerator::addChild(&block, words("profileEndingsNote",
            "How each match ended, never who was right.", "create-fine"));
        ComponentGenerator::addChild(&side, block);
    }
    ui::Component topicsBlock = classed("profileTopics", "prof-block");
    ui::Component topicsHead = classed("profileTopicsHead", "create-label-row");
    ComponentGenerator::addChild(&topicsHead, words("profileTopicsHeading", "Topics", "create-h2"));
    ComponentGenerator::addChild(&topicsHead, wipTag("profileTopicsWip"));
    ComponentGenerator::addChild(&topicsBlock, topicsHead);
    ui::Component topicsPanel = classed("profileTopicsPanel", "create-panel");
    ComponentGenerator::addChild(&topicsPanel, words("profileTopicsText", "Shown once debates have topics.", "create-hint"));
    ComponentGenerator::addChild(&topicsBlock, topicsPanel);
    ComponentGenerator::addChild(&side, topicsBlock);
    ComponentGenerator::addChild(&cols, side);
    ComponentGenerator::addChild(&wrap, cols);
    ComponentGenerator::addChild(page, wrap);
}

// "Start a debate", at the bottom of every tab: one link. For a visitor
// the press becomes the sign-in modal and is replayed after sign-in; for
// a signed-in user it opens the create dialog below.
// Whether the create dialog should be on the page: asked for, or busy
// generating, or with something to say about the last generation.
bool createDialogOpen(const rendering_info::HomePageRenderingInfo& info) {
    const user_engagement::AiJobStatus& aiJob = info.ai_job();
    const bool busy = aiJob.pending() || !aiJob.error().empty() || !aiJob.note().empty();
    return info.home_view().create_open() || busy;
}

// ---- The New debate page ------------------------------------------------
// One page for both kinds: an open debate or a 1v1 match. The form on the
// left changes with the kind; the panel on the right sums it up and holds
// Create. Every choice is a press (createChoice_<what>_<value>) kept in
// HomeView.create_draft with what the boxes held, so nothing typed is lost.

// A choice among several: the pressed one is lit. With `wip`, it can't be
// pressed and says why.
ui::Component createChip(const std::string& id, const std::string& label, bool on,
                         const std::string& wip = std::string()) {
    ui::Component b = ComponentGenerator::createButton(id, label, "", "", "", "", "", "", "");
    css(&b, {{"background", on ? "var(--accent-soft)" : "var(--panel-2)"},
             {"border", on ? "1px solid var(--accent)" : (wip.empty() ? "1px solid transparent" : "1px dashed var(--line-strong)")},
             {"color", on ? "var(--accent-hover)" : "var(--text-2)"}, {"border-radius", "8px"},
             {"padding", spacing::Pad(2, 3)}, {"font-size", "14.5px"}, {"font-weight", "600"},
             {"height", "auto"}, {"white-space", "nowrap"}});
    if (!wip.empty()) {
        ComponentGenerator::addAttribute(&b, "data-disabled", wip);
        css(&b, {{"opacity", "0.55"}});
    }
    return b;
}

// Who a generated debate's claims are posted as: the same words as
// ConnectionsDebateBuilder::AuthorName() (not included here: it would pull
// the moderator into the page code). A test holds the two together.
std::string ConnectionsAuthor() { return "Article"; }

ui::Component wipTag(const std::string& id) { return words(id, "WIP", "create-wip"); }

// A label, an optional hint, then what goes under it.
ui::Component createField(const std::string& id, const std::string& label, const std::string& hint,
                          bool wip = false, const std::string& aside = std::string()) {
    ui::Component field = classed(id, "create-field");
    ui::Component head = classed(id + "Head", "create-label-row");
    ComponentGenerator::addChild(&head, words(id + "Label", label, "create-label"));
    if (!aside.empty()) ComponentGenerator::addChild(&head, words(id + "Aside", aside, "create-aside"));
    if (wip) ComponentGenerator::addChild(&head, wipTag(id + "Wip"));
    ComponentGenerator::addChild(&field, head);
    if (!hint.empty()) ComponentGenerator::addChild(&field, words(id + "Hint", hint, "create-hint"));
    return field;
}

ui::Component chipRow(const std::string& id) { return classed(id, "create-seg"); }

// A text box on this page, holding what was typed before the last press.
ui::Component createBox(const std::string& id, const std::string& placeholder, const std::string& value) {
    return ComponentGenerator::createInput(id, placeholder, id, "", "", "", "", "", "create-input", value);
}

// One match rule: what it is on the left, its choices on the right.
ui::Component ruleRow(const std::string& what, const std::string& title, const std::string& hint,
                      const std::vector<std::pair<std::string, int64_t>>& choices, int64_t current) {
    ui::Component row = classed("createRule_" + what, "create-rule");
    ui::Component about = classed("createRuleAbout_" + what, "create-rule-about");
    ComponentGenerator::addChild(&about, words("createRuleTitle_" + what, title, "create-rule-title"));
    ComponentGenerator::addChild(&about, words("createRuleHint_" + what, hint, "create-hint"));
    ComponentGenerator::addChild(&row, about);
    ui::Component seg = chipRow("createRuleChoices_" + what);
    for (const auto& c : choices) {
        ComponentGenerator::addChild(&seg, createChip("createChoice_" + what + "_" + std::to_string(c.second),
                                                      c.first, c.second == current));
    }
    ComponentGenerator::addChild(&row, seg);
    return row;
}

std::string timeWords(int64_t seconds) {
    switch (seconds) {
        case 10 * 60: return "10 minutes";
        case 60 * 60: return "1 hour";
        case 24 * 60 * 60: return "24 hours";
        case 7 * 24 * 60 * 60: return "7 days";
        case -1: return "No limit";
        default: return "48 hours";
    }
}

// One line of the summary: what, then its value.
ui::Component sumRow(const std::string& id, const std::string& what, const std::string& value) {
    ui::Component row = classed("createSum_" + id, "create-sum-row");
    ComponentGenerator::addChild(&row, words("createSumWhat_" + id, what, "create-sum-what"));
    ComponentGenerator::addChild(&row, words("createSumValue_" + id, value, "create-sum-value"));
    return row;
}

// Where a generation stands, under Generate in the summary: working on it
// (with Cancel), or what came of it. Kept from the old dialog.
void addGenerateStatus(ui::Component* sum, const user_engagement::AiJobStatus& aiJob) {
    if (aiJob.pending()) {
        // Marker id ends in SummaryPending so the existing poll picks it up.
        ComponentGenerator::addChild(sum, words("generationSummaryPending",
            "Reading the passage and building the debate... " + std::to_string(aiJob.elapsed_seconds()) +
                "s elapsed", "create-hint"));
        ComponentGenerator::addChild(sum, words("generationPendingHint",
            "This usually takes a minute or two.", "create-hint"));
    }
    if (!aiJob.error().empty()) ComponentGenerator::addChild(sum, words("generationError", aiJob.error(), "create-error"));
    if (!aiJob.note().empty()) {
        ComponentGenerator::addChild(sum, words("generationNote", aiJob.note(), "create-hint"));
        ComponentGenerator::addChild(sum, bigButton("dismissAiNoticeButton", "Dismiss", false));
    }
}

void addCreatePage(ui::Component* page, const rendering_info::HomePageRenderingInfo& info) {
    const user_engagement::CreateDraft& d = info.home_view().create_draft();
    const bool duels = site_switches::DuelsOn();
    const bool match = duels && d.match();
    const debate::DuelSettings& x = d.settings();
    const std::string preset = d.preset().empty() ? "standard" : d.preset();
    // An open debate can also be built by the AI from a pasted passage, where
    // the model is on. While one is being built the page shows that way.
    const user_engagement::AiJobStatus& aiJob = info.ai_job();
    const bool aiOn = !match && ai_availability::EnabledFor(info.viewer_is_admin());
    const bool generating = aiOn && (d.generate() || aiJob.pending());

    ui::Component wrap = classed("createWrap", "create-wrap");
    ui::Component head = classed("createHead", "create-head");
    ComponentGenerator::addChild(&head, words("createTitle", "New debate", "create-title"));
    ComponentGenerator::addChild(&head, words("createSub", "Pick a kind, write the claim, and you're in.", "create-sub"));
    ComponentGenerator::addChild(&wrap, head);

    // The two kinds. A 1v1 match only where the server offers them.
    if (duels) {
        ui::Component kinds = classed("createKinds", "create-kinds");
        auto kind = [&](const std::string& value, const std::string& title, const std::string& about, bool on) {
            ui::Component k = classed("createChoice_kind_" + value, std::string("create-kind") + (on ? " create-kind-on" : ""));
            ComponentGenerator::addAttribute(&k, "data-click", "true");
            ComponentGenerator::addChild(&k, classed("createKindDot_" + value, "create-kind-dot"));
            ui::Component body = classed("createKindBody_" + value, "create-kind-body");
            ComponentGenerator::addChild(&body, words("createKindTitle_" + value, title, "create-kind-title"));
            ComponentGenerator::addChild(&body, words("createKindAbout_" + value, about, "create-kind-about"));
            ComponentGenerator::addChild(&k, body);
            ComponentGenerator::addChild(&kinds, k);
        };
        kind("open", "Open debate", "Anyone can add claims, challenges and replies. No turns and no clock. Nobody wins.", !match);
        kind("match", "1v1 match", "You and one opponent take turns. You defend the claim; they attack it. You set the rules.", match);
        ComponentGenerator::addChild(&wrap, kinds);
    }

    ui::Component cols = classed("createCols", "create-cols");
    ui::Component form = classed("createForm", "create-form");

    // ---- The claim
    ui::Component claimBlock = classed("createClaimBlock", "create-block");
    ComponentGenerator::addChild(&claimBlock, words("createClaimHeading", "The claim", "create-h2"));
    if (aiOn) {
        ui::Component how = createField("createHowField", "How do you want to start?", "");
        ui::Component seg = chipRow("createHowChoices");
        ComponentGenerator::addChild(&seg, createChip("createChoice_write_me", "Write it myself", !generating));
        ComponentGenerator::addChild(&seg, createChip("createChoice_write_ai", "Generate from a source", generating));
        ComponentGenerator::addChild(&how, seg);
        ComponentGenerator::addChild(&claimBlock, how);
    }
    if (generating) {
        ui::Component about = createField("createGenTopicField", "What should the debate be about?",
                                          "A question or a claim. A claim becomes the main claim as written.");
        ComponentGenerator::addChild(&about, createBox("generateTopicInput", "Example: Should school start at 9am?",
                                                       d.generate_topic()));
        ComponentGenerator::addChild(&claimBlock, about);
        ui::Component source = createField("createGenSourceField", "The source",
            "Paste an article or passage. The AI only uses what is written here.");
        ComponentGenerator::addChild(&source, ComponentGenerator::createTextarea(
            "generatePassageInput", "Paste the text here", "passage", 10));
        ComponentGenerator::addChild(&source, words("createGenCheck",
            "The AI drafts the claims and how they connect from this text alone. They are posted under the "
            "name \xE2\x80\x9C" + ConnectionsAuthor() + "\xE2\x80\x9D, not yours; you join as a member. "
            "Check each one against the source before anyone relies on it.", "create-note"));
        ComponentGenerator::addChild(&claimBlock, source);
    } else {
        ui::Component claimField = createField("createClaimField", "Main claim", "One sentence that someone could disagree with.");
        ui::Component claimBox = ComponentGenerator::createTextarea(
            "topicInput", "Example: School should start no earlier than 9am.", "topic", 3);
        ComponentGenerator::addAttribute(&claimBox, "defaultValue", d.claim());
        ComponentGenerator::addChild(&claimField, claimBox);
        ComponentGenerator::addChild(&claimBlock, claimField);
        ui::Component titleField = createField("createTitleField", "Title", "", false, "(optional)");
        ComponentGenerator::addChild(&titleField, createBox("createTitleInput", "Leave empty to use the claim as the title", d.title()));
        ComponentGenerator::addChild(&claimBlock, titleField);
        if (!match) {
            ui::Component said = createField("createSaidField", "Who says this?", "");
            ui::Component seg = chipRow("createSaidChoices");
            ComponentGenerator::addChild(&seg, createChip("createChoice_said_me", "I do", !d.quoting()));
            ComponentGenerator::addChild(&seg, createChip("createChoice_said_quote", "I'm quoting someone", d.quoting()));
            ComponentGenerator::addChild(&said, seg);
            if (d.quoting()) {
                ui::Component quote = classed("createQuoteFields", "create-stack");
                ComponentGenerator::addChild(&quote, createBox("createVoiceInput", "Their name", d.voice()));
                ComponentGenerator::addChild(&quote, createBox("createSourceInput", "Link to where they said it", d.source_url()));
                ComponentGenerator::addChild(&said, quote);
            }
            ComponentGenerator::addChild(&claimBlock, said);
        }
    }
    ui::Component topicField = createField("createTopicField", "Topic", "", true);
    ui::Component topicSeg = chipRow("createTopicChoices");
    ComponentGenerator::addChild(&topicSeg, createChip("createTopicPick", "Choose a topic", false,
        "Topics aren't built yet."));
    ComponentGenerator::addChild(&topicField, topicSeg);
    ComponentGenerator::addChild(&claimBlock, topicField);
    ComponentGenerator::addChild(&form, claimBlock);

    if (match) {
        // ---- The opponent. Only the creator-defends, invite-link match exists today.
        ui::Component opp = classed("createOpponentBlock", "create-block");
        ComponentGenerator::addChild(&opp, words("createOpponentHeading", "Your opponent", "create-h2"));
        ui::Component side = createField("createSideField", "Your side", "");
        ui::Component sideSeg = chipRow("createSideChoices");
        ComponentGenerator::addChild(&sideSeg, createChip("createSideDefend", "I defend the claim", true));
        ComponentGenerator::addChild(&sideSeg, createChip("createSideAttack", "I attack the claim", false,
            "Not built yet: the person who makes a match defends its claim."));
        ComponentGenerator::addChild(&sideSeg, wipTag("createSideWip"));
        ComponentGenerator::addChild(&side, sideSeg);
        ComponentGenerator::addChild(&opp, side);
        ui::Component join = createField("createJoinField", "How do they join?",
            d.opponent_name().empty() ? std::string()
                : "You came from " + d.opponent_name() + "'s profile. Naming an opponent isn't built yet, so send " +
                  d.opponent_name() + " the invite link once the match is made. Whoever opens the link first can take the seat.");
        ui::Component joinSeg = chipRow("createJoinChoices");
        ComponentGenerator::addChild(&joinSeg, createChip("createJoinLink", "Send an invite link", true));
        ComponentGenerator::addChild(&joinSeg, createChip("createJoinName", "Pick a user", false,
            "Not built yet: an opponent joins with the invite link."));
        ComponentGenerator::addChild(&joinSeg, wipTag("createJoinWip"));
        ComponentGenerator::addChild(&join, joinSeg);
        ComponentGenerator::addChild(&opp, join);
        ComponentGenerator::addChild(&form, opp);

        // ---- The rules (utils/Duel.h), with the presets over them.
        ui::Component rules = classed("createRulesBlock", "create-block");
        ComponentGenerator::addChild(&rules, words("createRulesHeading", "Match rules", "create-h2"));
        ui::Component presetField = createField("createPresetField", "Start from a preset", "");
        ui::Component presetSeg = chipRow("createPresetChoices");
        for (const auto& p : std::vector<std::pair<std::string, std::string>>{
                 {"quick", "Quick (live)"}, {"standard", "Standard"}, {"relaxed", "Relaxed"}, {"custom", "Custom"}}) {
            ComponentGenerator::addChild(&presetSeg, createChip("createChoice_preset_" + p.first, p.second, preset == p.first));
        }
        ComponentGenerator::addChild(&presetField, presetSeg);
        ComponentGenerator::addChild(&rules, presetField);
        ui::Component panel = classed("createRulesPanel", "create-panel");
        ComponentGenerator::addChild(&panel, ruleRow("time", "Time per turn", "How long each player has to end a turn.",
            {{"10 min", 600}, {"1 hour", 3600}, {"24 h", 86400}, {"48 h", 0}, {"7 days", 604800}, {"No limit", -1}},
            x.turn_seconds()));
        if (x.turn_seconds() != -1) {
            ComponentGenerator::addChild(&panel, ruleRow("timeout", "If time runs out",
                "What happens to a player who doesn't end a turn in time.",
                {{"They lose the match", 0}, {"The turn passes", 1}}, x.timeout_passes() ? 1 : 0));
        }
        ComponentGenerator::addChild(&panel, ruleRow("answer", "Must answer before ending a turn",
            "Yes: you can't end your turn while a challenge against you is unanswered. No: it stays marked unanswered.",
            {{"Yes", 0}, {"No", 1}}, x.answers_optional() ? 1 : 0));
        ComponentGenerator::addChild(&panel, ruleRow("cap", "New challenges per turn", "Answers to challenges against you don't count.",
            {{"1", 1}, {"3", 0}, {"5", 5}, {"No limit", -1}}, x.challenges_per_turn()));
        ComponentGenerator::addChild(&panel, ruleRow("limit", "Turn limit", "When it's reached, the match ends with no winner named.",
            {{"None", 0}, {"10", 10}, {"20", 20}}, x.turn_limit()));
        ComponentGenerator::addChild(&panel, ruleRow("first", "Who goes first", "The attacker usually opens with the first challenge.",
            {{"Attacker", 0}, {"Defender", 1}}, x.defender_first() ? 1 : 0));
        ComponentGenerator::addChild(&rules, panel);
        ComponentGenerator::addChild(&form, rules);
    }
    ComponentGenerator::addChild(&cols, form);

    // ---- The summary, with Create
    ui::Component side = classed("createSide", "create-side");
    ComponentGenerator::addChild(&side, words("createSumHeading", match ? "Your match" : "Your debate", "create-h2"));
    ui::Component sum = classed("createSummary", "create-panel create-sum");
    // The claim as it is being typed (TextComponent data-mirror).
    ui::Component claimLine = words("createSumClaim",
        generating ? "Your topic will show here" : "Your claim will show here", "create-sum-claim");
    ComponentGenerator::addAttribute(&claimLine, "data-mirror", generating ? "generateTopicInput" : "topicInput");
    ComponentGenerator::addChild(&sum, claimLine);
    ComponentGenerator::addChild(&sum, words("createSumBy",
        match ? "You defend. Your opponent attacks."
              : generating ? "Drafted by AI from your source, posted as \xE2\x80\x9C" + ConnectionsAuthor() + "\xE2\x80\x9D"
              : d.quoting() ? "Quoted, with a link to where they said it" : "Claimed by you",
        "create-sum-by"));
    ui::Component list = classed("createSumList", "create-sum-list");
    if (match) {
        ComponentGenerator::addChild(&list, sumRow("kind", "Kind", "1v1 match"));
        if (!d.opponent_name().empty()) {
            ComponentGenerator::addChild(&list, sumRow("opponent", "Meant for", d.opponent_name() + " (by invite link)"));
        }
        ComponentGenerator::addChild(&list, sumRow("time", "Time per turn", timeWords(x.turn_seconds())));
        if (x.turn_seconds() != -1) {
            ComponentGenerator::addChild(&list, sumRow("timeout", "If time runs out",
                x.timeout_passes() ? "The turn passes" : "They lose the match"));
        }
        ComponentGenerator::addChild(&list, sumRow("answer", "Must answer first", x.answers_optional() ? "No" : "Yes"));
        const int cap = x.challenges_per_turn();
        ComponentGenerator::addChild(&list, sumRow("cap", "New challenges per turn",
            cap == -1 ? "No limit" : std::to_string(cap == 0 ? duel::kNewChallengesPerTurn : cap)));
        ComponentGenerator::addChild(&list, sumRow("limit", "Turn limit",
            x.turn_limit() == 0 ? "None" : std::to_string(x.turn_limit()) + " turns"));
        ComponentGenerator::addChild(&list, sumRow("first", "Goes first", x.defender_first() ? "Defender" : "Attacker"));
    } else if (site_switches::DuelsOn()) {
        // Set against the 1v1 choice: what an open debate is instead.
        ComponentGenerator::addChild(&list, sumRow("kind", "Kind", "Open debate"));
        if (generating) ComponentGenerator::addChild(&list, sumRow("from", "Built from", "The text you paste"));
        ComponentGenerator::addChild(&list, sumRow("who", "Who can take part", "Anyone signed in"));
        ComponentGenerator::addChild(&list, sumRow("clock", "Turns and clock", "None"));
        ComponentGenerator::addChild(&list, sumRow("winner", "Winner", "Never named"));
    } else if (generating) {
        // With 1v1 off there is only the open debate: no settings to list,
        // none that can be changed (Roger, Dec 25).
        ComponentGenerator::addChild(&list, sumRow("from", "Built from", "The text you paste"));
    }
    if (list.children_size() > 0) ComponentGenerator::addChild(&sum, list);
    if (match) {
        ui::Component invite = classed("createInvite", "create-invite");
        ComponentGenerator::addChild(&invite, words("createInviteTitle", "Invite link", "create-invite-title"));
        ComponentGenerator::addChild(&invite, words("createInviteText",
            "You get a link to send after you create the match. Rules lock when your opponent accepts.", "create-hint"));
        ComponentGenerator::addChild(&sum, invite);
    }
    if (generating) {
        ui::Component go = aiJob.pending() ? bigButton("cancelAiWorkButton", "Cancel generating", false)
                                           : bigButton("generateDebateButton", "Generate debate", true);
        css(&go, {{"width", "100%"}});
        ComponentGenerator::addChild(&sum, go);
        addGenerateStatus(&sum, aiJob);
        ComponentGenerator::addChild(&sum, words("createFine",
            "The debate appears in your list when it is done.", "create-fine"));
    } else {
        ui::Component go = bigButton(match ? "submitDuelButton" : "submitButton",
                                     match ? "Create match and get invite link" : "Create debate", true);
        css(&go, {{"width", "100%"}});
        ComponentGenerator::addChild(&sum, go);
        ComponentGenerator::addChild(&sum, words("createFine",
            match ? "The result says only how it ended, never who was right." : "You can add claims and sources right after.",
            "create-fine"));
    }
    ui::Component cancel = ComponentGenerator::createButton(
        "closeCreateDebateButton", "Cancel", "", "bg-transparent", "", "", "", "", "text-sm self-center");
    ComponentGenerator::addChild(&sum, cancel);
    ComponentGenerator::addChild(&side, sum);
    ComponentGenerator::addChild(&cols, side);

    ComponentGenerator::addChild(&wrap, cols);
    ComponentGenerator::addChild(page, wrap);
}

}  // namespace

// The tab to draw: "home", "explore" or "mine". "Your debates" is a signed-in
// reader's only; anything else is Home.
std::string HomePageGenerator::ActiveTab(const user_engagement::HomeView& view, bool visitor) {
    (void)visitor;
    if (view.home_tab() == "explore") return "explore";
    if (view.home_tab() == "about") return "about";
    // "mine" was the old Your debates tab: the hub has it now.
    return "home";
}

ui::Page HomePageGenerator::GenerateHomePage(const rendering_info::HomePageRenderingInfo& info) {
    ui::Page page;
    page.set_page_id("home");
    // A developer's title bar; LayoutGenerator drops it unless DEBATE_DEV_CHROME=1.
    page.set_title("Debate Topic Entry | commit: " GIT_COMMIT_HASH);

    ui::Component main = ComponentGenerator::createContainer(
        "main", "min-h-screen flex flex-col items-center gap-6", "bg-gray-900", "p-8", "", "", "", "text-white");
    // A document with no chat: the header, then one scrolling column.
    ComponentGenerator::addAttribute(&main, "data-layout", "document");

    // The site's name, the tabs and Sign in / Sign out are on the header,
    // which LayoutGenerator puts above every page. The column is the page
    // region; its css is the reading column's.
    ui::Component column = box("homeColumn", {
        {"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(5)},
        {"max-width", "980px"},
    });
    ComponentGenerator::addAttribute(&column, "data-region", "page");

    const bool visitor = anonymous_user::IsAnonymousUsername(info.viewer_username());
    const std::string tab = ActiveTab(info.home_view(), visitor);
    const long long now = static_cast<long long>(std::time(nullptr));
    // The hub and Explore use the page's width (index.css .hub-wrap,
    // .explore-wrap); About, a profile and the admin views keep the reading
    // column, since long lines of running text are hard to read.
    const user_engagement::HomeView& hv = info.home_view();
    if ((hv.profile_user_id() == 0 && (tab == "home" || tab == "explore")) ||
        (hv.profile_user_id() > 0 && !hv.import_open() && !hv.activity_open())) {
        css(&column, {{"max-width", "1600px"}});
    }

    // A 1v1 match is listed under its players' own debates and nowhere else.
    // A hidden debate (SiteSwitches.h) is left out of Home and Explore, but its
    // members still see it under their own debates.
    std::vector<const Topic*> topics, matches, listed;
    for (const auto& topic : info.available_debates()) {
        if (topic.duel_line().empty()) {
            topics.push_back(&topic);
            if (!site_switches::Hidden(topic.debate_root_claim_id())) listed.push_back(&topic);
        } else if (topic.viewer_is_member()) {
            matches.push_back(&topic);
        }
    }

    // Delete is the creator's alone, never a visitor's, and only until
    // someone else adds to the debate (utils/DebateLock.h).
    const bool mayDelete = info.can_create_or_join_debates() && !visitor;
    auto canDelete = [&](const Topic& topic) {
        return mayDelete && !topic.is_challenge() && info.viewer_user_id() > 0 &&
               topic.creator_id() == info.viewer_user_id() && !topic.others_added();
    };

    // The New debate page, a signed-in user's only; a visitor's press turned
    // into the sign-in modal before it got here.
    const bool creating = info.can_create_or_join_debates() && !visitor && createDialogOpen(info);
    if (creating) {
        css(&column, {{"max-width", "1600px"}});
        addCreatePage(&column, info);
    } else if (info.home_view().profile_user_id() > 0) {
        addProfile(&column, topics, info, now);
    } else if (tab == "explore" && info.home_view().explore_people()) {
        addPeopleTab(&column, info);
    } else if (tab == "explore") {
        addExploreTab(&column, listed, info, now, canDelete);
    } else if (tab == "about") {
        addAbout(&column, listed);
    } else {
        addHub(&column, listed, matches, info, now, visitor, canDelete);
    }

    // The foot of the page: what the site keeps about you, who to write to,
    // and the build.
    ui::Component footer = ComponentGenerator::createContainer("homeFooter", "w-full", "", "", "", "", "", "");
    css(&footer, {{"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"}, {"justify-content", "center"}, {"gap", spacing::Step(4)}, {"margin-top", spacing::Step(4)}});
    ui::Component privacy = text("homePrivacyLink", "Privacy",
        {{"color", "var(--text-3)"}, {"font-size", "11px"}, {"font-weight", "400"}, {"margin", "0"}});
    ComponentGenerator::addAttribute(&privacy, "data-href", "/privacy.html");
    ComponentGenerator::addChild(&footer, privacy);
    // Feedback opens its form over this page (LayoutGenerator).
    ui::Component feedback = linkButton("openFeedback_footer", "Feedback");
    css(&feedback, {{"color", "var(--text-3)"}, {"font-size", "11px"}, {"align-self", "auto"}, {"line-height", "inherit"}});
    ComponentGenerator::addChild(&footer, feedback);
    ui::Component contact = text("homeContactLink", "rogerfang28@gmail.com",
        {{"color", "var(--text-3)"}, {"font-size", "11px"}, {"font-weight", "400"}, {"margin", "0"}});
    ComponentGenerator::addAttribute(&contact, "data-href", "mailto:rogerfang28@gmail.com");
    // The about page gives it already, under "Who made this".
    if (tab != "about" || creating) ComponentGenerator::addChild(&footer, contact);
    ComponentGenerator::addChild(&footer, text("homeBuild", "commit " GIT_COMMIT_HASH,
        {{"color", "var(--text-3)"}, {"font-size", "11px"}, {"font-weight", "400"}, {"margin", "0"}}));
    ComponentGenerator::addChild(&column, footer);

    // The regions stand in a row of their own under the header; here the
    // page region is the only one.
    ui::Component content = ComponentGenerator::createContainer("homeContentRow", "w-full", "", "", "", "", "", "");
    ComponentGenerator::addChild(&content, column);
    ComponentGenerator::addChild(&main, content);
    *page.add_components() = main;
    return page;
}
