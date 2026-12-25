#include "../../../../../utils/Spacing.h"
#include "BriefView.h"

#include "../StepView/StepView.h"
#include "../../../ComponentGenerator.h"
#include "../../../../../database/virtualrenderer/VRUserDatabase.h"
#include "../../../../../utils/DebateBrief.h"
#include "../../../../../utils/Ordered.h"
#include "../../../../../utils/AiAvailability.h"
#include "../../../../../utils/SubdebateTally.h"
#include "../../../../../utils/CommonGround.h"
#include "../../../../../utils/OneSided.h"
#include "../../../../../utils/BriefLayout.h"
#include "../../../../../utils/PartState.h"
#include "../../../../../utils/SiteSwitches.h"
#include "../../../../../utils/Branch.h"
#include "../../../../../utils/BasisRegistry.h"
#include "../../../../../utils/ClaimVoice.h"
#include "../../../../utils/UserNameResolver.h"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

using Rules = std::vector<std::pair<std::string, std::string>>;

void css(ui::Component* component, const Rules& rules) {
    for (const auto& rule : rules) {
        (*component->mutable_css())[rule.first] = rule.second;
    }
}

// A TEXT with real CSS. TextComponent restyles anything it is not told
// explicitly, so the words here always say what they want.
ui::Component text(const std::string& id, const std::string& words, const Rules& rules) {
    ui::Component component = ComponentGenerator::createText(id, words, "", "", "", "");
    css(&component, rules);
    return component;
}

// The theme's tokens (index.css), so the Brief is painted from the same
// palette as every other page: captions in text 3, prose in text 2.
const Rules kCaption = {
    {"color", "var(--text-3)"}, {"font-size", "12px"}, {"font-weight", "600"},
    {"letter-spacing", "0.06em"}, {"text-transform", "uppercase"}, {"margin", "0"},
};
const Rules kBody = {
    {"color", "var(--text-2)"}, {"font-size", "14px"}, {"line-height", "1.6"}, {"margin", "0"},
};
const Rules kMuted = {
    {"color", "var(--text-3)"}, {"font-size", "13px"}, {"line-height", "1.5"}, {"margin", "0"},
};
const Rules kLead = {
    {"color", "var(--text)"}, {"font-size", "15.5px"}, {"line-height", "1.55"}, {"font-weight", "400"}, {"margin", "0"},
};

// How many exchanges the top of the Brief reads out one by one. Past this it
// gives the count and the nearest ones, and the rest are below.
constexpr size_t kLeadLines = 3;

// How many claims a focus view unfolds before it folds the rest: the map's
// rule too (see branch::UnfoldCap).
int unfoldCap() { return branch::UnfoldCap(); }

// How a count splits between the two sides: "2 for it and 3 against it", or,
// when one side has none, "all against it" ("both" for two, plain for one).
std::string sideSplit(int forN, int againstN) {
    if (forN > 0 && againstN > 0) {
        return std::to_string(forN) + " for it and " + std::to_string(againstN) + " against it";
    }
    const int n = forN + againstN;
    const std::string side = forN > 0 ? "for it" : "against it";
    if (n <= 1) return side;
    return std::string(n == 2 ? "both " : "all ") + side;
}
// The same, after "N things": ": 2 for it and 3 against it" or ", all against it".
std::string splitAfterCount(int forN, int againstN) {
    return std::string(forN > 0 && againstN > 0 ? ": " : ", ") + sideSplit(forN, againstN);
}

// A bordered block with a caption. Every section of the page is one.
ui::Component card(const std::string& id, const std::string& caption) {
    ui::Component c = ComponentGenerator::createContainer(id, "w-full", "", "", "", "", "", "");
    css(&c, {
        {"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(2)},
        {"background", "var(--panel)"},
        // Each side separately: a card that marks itself overrides
        // border-left, and a "border" shorthand in the same unordered map
        // could flatten it.
        {"border-top", "1px solid var(--line)"}, {"border-right", "1px solid var(--line)"},
        {"border-bottom", "1px solid var(--line)"}, {"border-left", "1px solid var(--line)"},
        {"border-radius", "var(--radius)"}, {"padding", spacing::Pad(4, 4)},
    });
    if (!caption.empty()) {
        ComponentGenerator::addChild(&c, text(id + "Caption", caption, kCaption));
    }
    return c;
}

// A small round status dot (theme.html .dot): red while someone owes a
// reply, green when answered, grey otherwise.
ui::Component dot(const std::string& id, const std::string& color) {
    ui::Component d = ComponentGenerator::createContainer(id, "", "", "", "", "", "", "");
    css(&d, {{"width", "8px"}, {"height", "8px"}, {"min-width", "8px"}, {"border-radius", "9999px"},
             {"background", color}, {"flex", "0 0 auto"}, {"display", "block"}, {"gap", "0"}});
    return d;
}

ui::Component smallButton(const std::string& id, const std::string& label) {
    ui::Component b = ComponentGenerator::createButton(
        id, label, "", "bg-gray-700", "hover:bg-gray-600", "text-gray-200", "px-3 py-1.5",
        "rounded", "text-xs");
    css(&b, {{"align-self", "flex-start"}});
    return b;
}

// A plain inline link-looking button, for the "Part of" line.
ui::Component crumb(const std::string& id, const std::string& label) {
    ui::Component b = ComponentGenerator::createButton(id, label, "", "", "", "", "", "", "");
    css(&b, {{"background", "none"}, {"border", "none"}, {"padding", "0"}, {"color", "var(--accent)"},
             {"font-size", "13px"}, {"cursor", "pointer"}, {"text-decoration", "underline"},
             {"text-align", "left"}, {"white-space", "normal"}, {"overflow-wrap", "anywhere"},
             {"height", "auto"}, {"min-width", "0"}, {"max-width", "100%"}});
    return b;
}

ui::Component row(const std::string& id) {
    ui::Component r = ComponentGenerator::createContainer(id, "w-full", "", "", "", "", "", "");
    css(&r, {{"display", "flex"}, {"flex-direction", "row"}, {"justify-content", "space-between"},
             {"align-items", "center"}, {"flex-wrap", "wrap"}, {"gap", spacing::Step(2)}});
    return r;
}

std::string quoted(const std::string& words) { return "\xE2\x80\x9C" + words + "\xE2\x80\x9D"; }

// Ends a sentence with a full stop, unless a quote at its end already did.
std::string endSentence(const std::string& words) {
    const std::string close = "\xE2\x80\x9D";
    if (words.size() > close.size() && words.compare(words.size() - close.size(), close.size(), close) == 0) {
        const char last = words[words.size() - close.size() - 1];
        if (last == '.' || last == '?' || last == '!') return words;
    }
    return words + ".";
}

// Whether a name, or a list of them, is more than one person: "Ian Plimer,
// Joe Bloggs", "Soon & Baliunas", "Neukom et al.".
bool pluralName(const std::string& names) {
    return names.find(',') != std::string::npos || names.find(" & ") != std::string::npos ||
           names.find(" and ") != std::string::npos || names.find("et al") != std::string::npos;
}

// "Ian Plimer has" / "Soon & Baliunas have".
std::string hasOrHave(const std::string& names) {
    return names + (pluralName(names) ? " have" : " has");
}

// At most `max` bytes, cut at a space, with an ellipsis.
std::string shortened(const std::string& words, size_t max) {
    if (words.size() <= max) return words;
    size_t cut = words.rfind(' ', max);
    if (cut == std::string::npos || cut < max / 2) cut = max;
    while (cut > 0 && (static_cast<unsigned char>(words[cut]) & 0xC0) == 0x80) --cut;  // not mid-character
    return words.substr(0, cut) + "\xE2\x80\xA6";
}

// One exchange in a sentence: who spoke last, and where that leaves the
// person whose claim it answers.
std::string lastWordLine(const DebateBrief::LastWord& w, const std::string& viewer) {
    using State = DebateBrief::LastWord::State;
    const std::string who = w.who == viewer ? "you" : w.who;
    const std::string answers = w.answers == viewer ? "You" : w.answers;
    std::string out = "Last word: " + (who.empty() ? std::string("someone") : who) + ", " + quoted(w.text);
    switch (w.state) {
        case State::Waiting:
            out += " " + (answers == "You" ? std::string("You have") : hasOrHave(answers)) + " not replied" +
                   (w.repliedBelow ? " directly." : ".");
            break;
        case State::Conceded: out += " " + answers + " conceded."; break;
        case State::Rejected: out += " " + answers + " marked it false."; break;
        case State::Withdrew: out += " " + answers + " no longer holds the claim it answers."; break;
        default: break;
    }
    return out;
}

int waitingCount(const DebateBrief::Facts& facts) {
    int n = 0;
    for (const auto& w : facts.lastWords) n += w.state == DebateBrief::LastWord::State::Waiting ? 1 : 0;
    return n;
}

/// Replies directly under a claim, for and against it.
struct DirectReplies {
    int forIt = 0;
    int againstIt = 0;
    int total() const { return forIt + againstIt; }
};

// An explainer under a heading: shown as it is, or, in the simple layout (see
// BriefLayout.h), folded behind a small "?" the reader opens in place.
ui::Component explainer(const std::string& id, const std::string& words, const Rules& rules, bool simple) {
    ui::Component t = text(id, words, rules);
    if (!simple) return t;
    ui::Component hint = ComponentGenerator::createContainer(id + "Hint", "", "", "", "", "", "", "");
    ComponentGenerator::addAttribute(&hint, "data-fold", "hint");
    css(&hint, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)}});
    ComponentGenerator::addChild(&hint, t);
    return hint;
}

// The top of the page: the state of play, in plain sentences, computed from
// the same facts as everything below it. With a few exchanges, each one's
// last word. With more, no tally of unanswered endings (every open line ends
// with one, so the number only measures size): what is directly under the
// claim, and the exchanges below carry the rest.
void addLead(ui::Component* column, const DebateBrief::Facts& facts, const std::string& viewer,
             const std::string& groupWords, bool focused, const DirectReplies& direct, bool simple) {
    const int waiting = waitingCount(facts);
    ui::Component lead = card("briefVerdict", "");
    css(&lead, {{"border-left", "3px solid " + std::string(waiting > 0 ? "var(--open)" : "var(--settled)")}});
    ComponentGenerator::addChild(&lead, text("briefVerdictPill",
        waiting > 0 ? "Still being argued" : "Nothing waiting for a reply",
        {{"color", waiting > 0 ? "var(--open)" : "var(--settled)"}, {"font-size", "12px"},
         {"font-weight", "600"}, {"letter-spacing", "0.06em"}, {"text-transform", "uppercase"}, {"margin", "0"}}));

    if (facts.rootIsGroup) {
        ComponentGenerator::addChild(&lead, text("briefVerdictText", groupWords, kLead));
    } else if (facts.lastWords.empty()) {
        ComponentGenerator::addChild(&lead, text("briefVerdictText",
            focused ? "Nobody has challenged anything here." : "Nobody has challenged anything in this debate.", kLead));
    } else if (facts.lastWords.size() > kLeadLines && direct.total() > 0) {
        const int n = direct.total();
        std::string words = std::string(focused ? "This claim" : "The main claim") + " has " + std::to_string(n) +
                            (n == 1 ? " direct reply" : " direct replies") +
                            splitAfterCount(direct.forIt, direct.againstIt) + ". " +
                            (focused ? "Each opens below as its own short exchange." : "The exchanges below take them one at a time.");
        ComponentGenerator::addChild(&lead, text("briefVerdictText", words, kLead));
    } else {
        for (size_t i = 0; i < facts.lastWords.size() && i < kLeadLines; ++i) {
            const DebateBrief::LastWord& w = facts.lastWords[i];
            ComponentGenerator::addChild(&lead, text("briefLastWord_" + std::to_string(w.claimId),
                lastWordLine(w, viewer), kLead));
        }
    }
    ComponentGenerator::addChild(&lead, explainer("briefComputedNote",
        "Worked out from the debate itself: who said what, and who has replied.",
        {{"color", "var(--text-3)"}, {"font-size", "12.5px"}, {"line-height", "1.4"}, {"margin", "0"}}, simple));
    ComponentGenerator::addChild(column, lead);
}

// What became of one side's claims, then how many there are: the words next
// to a bar, which measures shares of that side, not a score.
std::string becameOf(const SubdebateScore::Side& side) {
    if (side.claims == 0) return "none.";
    std::string parts;
    auto add = [&](int count, const std::string& what) {
        if (count == 0) return;
        parts += (parts.empty() ? "" : ", ") + std::to_string(count) + " " + what;
    };
    add(side.defended, "defended");
    if (side.challenged > 0) {
        std::string what = "still being challenged";
        if (side.unanswered > 0) what += " (" + std::to_string(side.unanswered) + " with no reply yet)";
        add(side.challenged, what);
    }
    add(side.conceded, "conceded");
    add(side.untouched, "never challenged");
    return parts + ". " + (side.claims == 1 ? std::string("1 claim.") : std::to_string(side.claims) + " claims in all.");
}

// For one side's line and its bar. The bar is shares of that side, so a side
// with more claims doesn't draw a bigger one.
void addSide(ui::Component* parent, const std::string& id, const std::string& name,
             const SubdebateScore::Side& side) {
    ComponentGenerator::addChild(parent, text(id, name + ": " + becameOf(side), kMuted));
    if (side.claims == 0) return;
    ui::Component bar = ComponentGenerator::createContainer(id + "Bar", "w-full", "", "", "", "", "", "");
    css(&bar, {{"display", "flex"}, {"flex-direction", "row"}, {"gap", "2px"}, {"height", "6px"},
               {"border-radius", "9999px"}, {"overflow", "hidden"}});
    auto segment = [&](const std::string& kind, int count, const std::string& color, const std::string& opacity = "1") {
        if (count == 0) return;
        ui::Component seg = ComponentGenerator::createContainer(id + kind, "", "", "", "", "", "", "");
        css(&seg, {{"flex", std::to_string(count) + " 1 0"}, {"min-width", "0"}, {"height", "6px"},
                   {"background", color}, {"opacity", opacity}, {"display", "block"}, {"gap", "0"}});
        ComponentGenerator::addChild(&bar, seg);
    };
    segment("Defended", side.defended, "var(--settled)");
    // Answered, but the answer was challenged in turn: paler than a
    // challenge nobody has replied to.
    segment("Challenged", side.challenged - side.unanswered, "var(--open)", "0.5");
    segment("Unanswered", side.unanswered, "var(--open)");
    segment("Conceded", side.conceded, "var(--concede)");
    segment("Untouched", side.untouched, "var(--line-strong)");
    ComponentGenerator::addChild(parent, bar);
}

}  // namespace

ui::Page BriefView::GenerateBriefPage(
    const rendering_info::FullDebateViewInfo& fullDebateInfo,
    const debate::Collection& storedCollection,
    VRUserDatabase& userDb,
    const user::User& viewerUser
) {
    // The Brief is all words about people, so it works in the names readers
    // see (display names, else usernames). Those are unique like usernames
    // (AccountService::SetDisplayName), so matching by them is as sound.
    // Claim statuses are stored by username: this copy is keyed by shown
    // name instead, so every name below is the same kind of name.
    ShownNames shown(userDb);
    debate::Collection collectionProto = storedCollection;
    for (auto& entry : *collectionProto.mutable_claims_by_id()) {
        debate::Claim& claim = entry.second;
        if (claim.user_statuses().empty()) continue;
        google::protobuf::Map<std::string, debate::ClaimStatus> byShownName;
        for (const auto& status : claim.user_statuses()) byShownName[shown.ofName(status.first)] = status.second;
        *claim.mutable_user_statuses() = byShownName;
    }
    ui::Page page;
    page.set_page_id("debate");
    page.set_title("commit: " GIT_COMMIT_HASH);

    const std::string viewerName = shown.ofName(fullDebateInfo.viewer_username());
    auto nameOf = [&](int id) -> std::string { return shown.ofId(id); };
    auto voiceOf = [&](int claimId) -> std::string {
        auto it = collectionProto.claims_by_id().find(claimId);
        return it == collectionProto.claims_by_id().end() ? std::string() : nameOf(ClaimVoiceId(it->second));
    };
    auto sentenceOf = [&](int claimId) -> std::string {
        auto it = collectionProto.claims_by_id().find(claimId);
        return it == collectionProto.claims_by_id().end() ? std::string() : it->second.sentence();
    };
    auto descriptionOf = [&](int claimId) -> std::string {
        auto it = collectionProto.claims_by_id().find(claimId);
        return it == collectionProto.claims_by_id().end() ? std::string() : it->second.description();
    };

    // The focus view: one claim's branch, read as a small debate of its own.
    // Everything said about it is computed on the whole branch, so folding
    // part of it away never changes what the page says.
    const branch::Tree tree = branch::TreeOf(collectionProto);
    const branch::FocusPick focus =
        branch::PickFocus(tree, viewerUser.current_scope().full_debate().focus_claim_id());
    const bool focused = focus.top > 0;
    const bool showAll = viewerUser.current_scope().full_debate().focus_show_all();
    const std::set<int> inBranch = focused ? branch::Below(tree, focus.top) : std::set<int>();

    // Everything on this page is computed from the debate. The model has one
    // place in the tool, the chat, and it is beside this page, not on it.
    const DebateBrief::Facts facts = focused
        ? DebateBrief::Compute(branch::BranchOf(collectionProto, focus.top), nameOf, focus.top)
        : DebateBrief::Compute(collectionProto, nameOf);
    // The simple layout (BriefLayout.h): a trial, for the debates switched on.
    const int layoutDebateId = [&] {
        auto root = collectionProto.claims_by_id().find(facts.rootClaimId);
        return root == collectionProto.claims_by_id().end() ? 0 : root->second.debate_id();
    }();
    const bool simple = brief_layout::Simple(layoutDebateId);

    // What both camps hold in their own words; see CommonGround.h.
    std::map<int, Agreement> agreements = FindAgreements(fullDebateInfo, nameOf);
    if (focused) {
        for (auto it = agreements.begin(); it != agreements.end();) {
            it = inBranch.count(it->first) ? std::next(it) : agreements.erase(it);
        }
    }
    auto scoresOf = [&]() {
        std::map<int, SubdebateScore> scores = ScoreSubdebates(fullDebateInfo);
        MarkAgreed(scores, agreements);
        return scores;
    };

    ui::Component container = ComponentGenerator::createContainer(
        "briefMain", "min-h-screen flex flex-col items-stretch", "bg-gray-900", "p-6", "", "", "", "gap-4");
    // A document: one scrolling reading column with the chat beside it. The
    // server says which part is which; the client lays them out.
    ComponentGenerator::addAttribute(&container, "data-layout", "document");

    // ---- Top bar: the tabs, under the site header (which has the way home) ----
    ui::Component topBar = ComponentGenerator::createContainer("briefTopBar", "w-full", "", "", "", "", "", "");
    css(&topBar, {{"display", "flex"}, {"flex-direction", "row"}, {"justify-content", "space-between"},
                  {"align-items", "center"}, {"flex-wrap", "wrap"}, {"gap", spacing::Step(2)}});
    ComponentGenerator::addChild(&topBar, StepView::BuildDebateTabs(true));
    ComponentGenerator::addChild(&container, topBar);

    // The brief on the left, the chat region on the right. The column is the
    // page region; its css is the reading column's (820px, as shell.html).
    ui::Component contentRow = ComponentGenerator::createContainer("briefContentRow", "w-full", "", "", "", "", "", "");
    ui::Component column = ComponentGenerator::createContainer("briefColumn", "", "", "", "", "", "", "");
    ComponentGenerator::addAttribute(&column, "data-region", "page");
    css(&column, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(3)},
                  {"max-width", "820px"}});

    // ---- Where this branch sits (focus only)------------------------------------
    // "Part of: Topic > ... > parent", each part a way back up; which side of
    // the topic this claim is on; the claim it answers, in full; and, if the
    // holder of that claim gave way to this one, that.
    if (focused) {
        const std::vector<int> path = branch::PathTo(tree, focus.top);
        if (path.size() > 1) {
            ui::Component where = card("briefWhere", "");
            ui::Component crumbs = ComponentGenerator::createContainer("briefWhereCrumbs", "w-full", "", "", "", "", "", "");
            css(&crumbs, {{"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"},
                          {"align-items", "baseline"}, {"gap", spacing::Step(1)}});
            ComponentGenerator::addChild(&crumbs, text("briefWhereLabel", "Part of:", kMuted));
            for (size_t i = 0; i + 1 < path.size(); ++i) {
                if (i > 0) ComponentGenerator::addChild(&crumbs, text("briefWhereSep_" + std::to_string(i), "\xE2\x80\xBA", kMuted));
                const int id = path[i];
                ComponentGenerator::addChild(&crumbs, crumb("briefFocus_path_" + std::to_string(i == 0 ? 0 : id),
                                                            shortened(sentenceOf(id), i == 0 ? 70 : 50)));
            }
            ComponentGenerator::addChild(&where, crumbs);

            // Which side of the topic: a challenge (or a subdebate against
            // the topic) on the way down changes sides; a reason keeps them.
            bool forTopic = true;
            for (size_t i = 1; i < path.size(); ++i) {
                auto step = tree.parentStep.find(path[i]);
                if (step != tree.parentStep.end() && step->second.against) forTopic = !forTopic;
            }
            const int root = path.front();
            bool rootIsGroup = false;
            for (const auto& entry : tree.under) {
                if (entry.first != root) continue;
                for (const branch::Step& s : entry.second) rootIsGroup = rootIsGroup || bases::Groups(s.basis);
            }
            const std::string topicWord = rootIsGroup ? "the topic" : "the main claim";

            // One line: where it sits. Directly under the topic, what it is to
            // the topic says the side; further down, the side and then the
            // claim it answers, in full.
            const int parent = path[path.size() - 2];
            const branch::Step& up = tree.parentStep.at(focus.top);
            const std::string parentWho = voiceOf(parent);
            std::string context;
            if (bases::Groups(up.basis)) {
                context = std::string("It is a subdebate ") + (up.against ? "against " : "for ") + topicWord;
            } else {
                const bool underRoot = parent == root;
                const std::string whose = parentWho.empty() ? std::string(underRoot ? "the main claim" : "the claim")
                                        : parentWho + "\xE2\x80\x99s " + (underRoot ? "main claim" : "claim");
                context = std::string(!up.against ? "It is a reason for " : up.againstItsStep ? "It challenges the step from " : up.againstReasoning ? "It challenges the reasoning for " : "It answers ") +
                          whose + ": " + quoted(sentenceOf(parent));
                if (!underRoot) {
                    context = std::string("On the side ") + (forTopic ? "for " : "against ") + topicWord + ". " + context;
                }
            }
            ComponentGenerator::addChild(&where, text("briefWhereParent", endSentence(context), kBody));
            for (int i = 0; i < fullDebateInfo.conceded_relation_ids_size() && i < fullDebateInfo.conceder_ids_size(); ++i) {
                if (fullDebateInfo.conceded_relation_ids(i) != up.relationId) continue;
                const std::string conceder = nameOf(fullDebateInfo.conceder_ids(i));
                ComponentGenerator::addChild(&where, text("briefWhereConceded",
                    (conceder.empty() ? std::string("Its holder") : conceder) + " conceded to this claim.",
                    {{"color", "var(--concede)"}, {"font-size", "14px"}, {"margin", "0"}}));
                break;
            }
            ComponentGenerator::addChild(&column, where);
        }
    }

    // One-sided parts (OneSided.h): the "Start here" lists, and the record a
    // conclusion's "agreed" must stand on.
    const auto parts = onesided::FindParts(collectionProto, onesided::ConcessionsOf(fullDebateInfo), nameOf);

    // A part's written conclusion (debate.Claim.conclusion), as a box: where
    // the part stands in plain words, one "Heading: text" per line. Nothing
    // when the claim has none, or when it fails the verdict-word guard.
    auto conclusionBox = [&](const std::string& id, int claimId, ui::Component* into, bool nameIt = false) {
        auto it = collectionProto.claims_by_id().find(claimId);
        if (it == collectionProto.claims_by_id().end() || it->second.conclusion().empty()) return;
        const std::string& words = it->second.conclusion();
        auto part = parts.find(claimId);
        if (!onesided::detail::ConclusionAllowed(words, part == parts.end() ? nullptr : &part->second)) return;
        ui::Component box = ComponentGenerator::createContainer(id, "w-full", "", "", "", "", "", "");
        css(&box, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)},
                   {"background", "var(--panel-2, var(--panel))"}, {"border-radius", "var(--radius)"},
                   {"border-top", "1px solid var(--line)"}, {"border-right", "1px solid var(--line)"},
                   {"border-bottom", "1px solid var(--line)"}, {"border-left", "3px solid var(--line-strong)"},
                   {"padding", spacing::Pad(3, 3)}});
        ComponentGenerator::addChild(&box, text(id + "Caption", "Conclusion", kCaption));
        // On a page drawn around another claim, say which part this is.
        if (nameIt) ComponentGenerator::addChild(&box, text(id + "On", "On the claim you opened: " + it->second.sentence(), kBody));
        ComponentGenerator::addChild(&box, text(id + "Label",
            "Plain-language summary of where this stands. It reports the record, not who is right.", kMuted));
        size_t start = 0;
        int n = 0;
        while (start <= words.size()) {
            size_t end = words.find('\n', start);
            if (end == std::string::npos) end = words.size();
            const std::string line = words.substr(start, end - start);
            if (!line.empty()) {
                ComponentGenerator::addChild(&box, text(id + "Line_" + std::to_string(n++), line, kBody));
            }
            start = end + 1;
        }
        ComponentGenerator::addChild(into, box);
    };

    // In the simple layout, everything past the first screen goes here, folded
    // under "More detail"; nothing is left out. Otherwise straight into the column.
    ui::Component more = ComponentGenerator::createContainer("briefMore", "w-full", "", "", "", "", "", "");
    ComponentGenerator::addAttribute(&more, "data-fold", "closed");
    ComponentGenerator::addAttribute(&more, "data-fold-title", "More detail");
    css(&more, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(3)}});
    ui::Component* sink = simple ? &more : &column;

    // ---- Title ------------------------------------------------------------------
    {
        ui::Component title = ComponentGenerator::createContainer("briefTitle", "w-full", "", "", "", "", "", "");
        css(&title, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)}});
        ComponentGenerator::addChild(&title, text("briefTitleCaption", focused ? "One part of the debate" : "The brief", kCaption));
        // The debate's own name, when it has one apart from its main claim: a
        // heading only, never part of anything computed.
        const std::string debateName = viewerUser.engagement().debating_info().debate_name();
        if (!focused && !debateName.empty()) {
            ComponentGenerator::addChild(&title, text("briefDebateName", debateName,
                {{"color", "var(--text-2)"}, {"font-size", "17px"}, {"font-weight", "600"}, {"margin", "2px 0 0"}}));
        }
        ComponentGenerator::addChild(&title, text("briefTitleText", facts.rootText,
            {{"color", "var(--text)"}, {"font-size", "24px"}, {"font-weight", "650"},
             {"line-height", "1.25"}, {"letter-spacing", "-0.01em"}, {"margin", spacing::Pad(1, 0, 0, 0)}}));
        if (!facts.rootHolder.empty()) {
            ComponentGenerator::addChild(&title, text("briefTitleWho", "Claimed by " + facts.rootHolder + (facts.rootHolder.back() == '.' ? "" : "."), kMuted));
        }
        if (!facts.rootDescription.empty()) {
            ComponentGenerator::addChild(&title, explainer("briefTitleNote", facts.rootDescription, kMuted, simple));
        }
        ComponentGenerator::addChild(&column, title);
        conclusionBox("briefConclusion", focused ? focus.top : facts.rootClaimId, &column);
        // A claim with nothing under it is drawn inside its parent's page.
        if (focused && focus.highlight > 0) conclusionBox("briefPickedConclusion", focus.highlight, &column, true);
        // The map is the Debate tab up top, which a newcomer misses: the
        // same press, said plainly, where they finish reading the summary.
        ui::Component toMap = smallButton("briefOpenMapButton", "See the whole argument as a map \xE2\x86\x92");
        css(&toMap, {{"font-size", "13px"}, {"padding", spacing::Pad(1, 3)}});
        ComponentGenerator::addChild(&column, toMap);
    }

    // ---- The parts (simple layout) ---------------------------------------------
    // One line per part under this page's claim (a claim joined by the grouping
    // kind, found by walking down until one is reached), in the order entered:
    // its short label (the claim itself when it has none) and printed size as
    // written (Claim.list_label and printed_size), and one of three words for where it stands, read off what
    // is already computed: Agreed (OneSided: conceded, or held by both camps),
    // Not challenged (SubdebateTally: nothing in it was ever challenged), else
    // Open. A line opens that part's own page.
    if (simple) {
        std::vector<int> partIds;
        std::set<int> seen;
        std::function<void(int)> walk = [&](int id) {
            if (!seen.insert(id).second) return;
            auto under = tree.under.find(id);
            if (under == tree.under.end()) return;
            for (const branch::Step& s : under->second) {
                if (bases::Groups(s.basis)) {
                    if (seen.insert(s.claimId).second) partIds.push_back(s.claimId);
                } else {
                    walk(s.claimId);
                }
            }
        };
        walk(focused ? focus.top : facts.rootClaimId);
        if (!partIds.empty()) {
            ui::Component list = card("briefParts", "The parts");
            ComponentGenerator::addChild(&list, explainer("briefPartsNote",
                "One line per part, in the order they were entered. Open one to read its conclusion, then the "
                "back-and-forth. Agreed: both sides hold it, or it was conceded. Open: it has been challenged "
                "and is not agreed. Not challenged: nothing in it has been challenged.",
                kMuted, simple));
            for (int id : partIds) {
                auto c = collectionProto.claims_by_id().find(id);
                if (c == collectionProto.claims_by_id().end()) continue;
                const std::string sid = std::to_string(id);
                const std::string label = c->second.list_label().empty() ? c->second.sentence()
                                                                         : c->second.list_label();
                const std::string word = part_state::WordFor(id, parts, fullDebateInfo);
                const std::string color = word == "Agreed" ? "var(--settled)"
                                        : word == "Not challenged" ? "var(--text-3)" : "var(--text-2)";
                ui::Component line = ComponentGenerator::createContainer("briefFocus_part_" + sid, "w-full", "", "", "", "", "", "");
                ComponentGenerator::addAttribute(&line, "data-click", "true");
                ComponentGenerator::addAttribute(&line, "title", "Read this part");
                css(&line, {{"display", "flex"}, {"flex-direction", "row"}, {"justify-content", "space-between"},
                            {"align-items", "baseline"}, {"gap", spacing::Step(3)}, {"padding", spacing::Pad(2, 1)},
                            {"border-top", "1px solid var(--line)"}, {"overflow", "visible"}});
                ui::Component left = ComponentGenerator::createContainer("briefPartLeft_" + sid, "", "", "", "", "", "", "");
                css(&left, {{"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"},
                            {"align-items", "baseline"}, {"gap", spacing::Pad(1, 2)}, {"min-width", "0"}, {"overflow", "visible"}});
                ComponentGenerator::addChild(&left, text("briefPartLabel_" + sid, label,
                    {{"color", "var(--text)"}, {"font-size", "14.5px"}, {"font-weight", "500"}, {"margin", "0"}}));
                if (!c->second.printed_size().empty()) {
                    ComponentGenerator::addChild(&left, text("briefPartSize_" + sid, c->second.printed_size(), kMuted));
                }
                ComponentGenerator::addChild(&line, left);
                ComponentGenerator::addChild(&line, text("briefPartState_" + sid, word,
                    {{"color", color}, {"font-size", "13px"}, {"font-weight", "600"}, {"margin", "0"},
                     {"white-space", "nowrap"}}));
                ComponentGenerator::addChild(&list, line);
            }
            ComponentGenerator::addChild(&column, list);
        }
    }

    // ---- The state of play ------------------------------------------------------
    {
        std::string groupWords;
        if (facts.rootIsGroup) {
            int against = 0;
            const std::map<int, SubdebateScore> scores = scoresOf();
            std::map<int, SubdebateScore> ours;
            for (const DebateBrief::Subdebate& sub : facts.subdebates) {
                if (sub.against) ++against;
                auto score = scores.find(sub.claimId);
                if (score != scores.end()) ours.insert(*score);
            }
            const int total = static_cast<int>(facts.subdebates.size());
            // "split into 4 subdebates for it and 7 against it", or, with one
            // side empty, "split into 6 subdebates, all against it".
            groupWords = std::string(focused ? "This part" : "This topic") + " is split into " +
                         (total - against > 0 && against > 0
                              ? std::to_string(total - against) + " subdebate" + (total - against == 1 ? "" : "s") +
                                    " for it and " + std::to_string(against) + " against it."
                              : std::to_string(total) + " subdebate" + (total == 1 ? "" : "s") +
                                    splitAfterCount(total - against, against) + ".");
            if (!ours.empty()) {
                const auto leads = LeadsByGroup(ours);
                if (!leads.empty()) groupWords += " " + leads.begin()->second.words();
            }
        }
        DirectReplies direct;
        auto under = tree.under.find(facts.rootClaimId);
        if (under != tree.under.end()) {
            for (const branch::Step& step : under->second) (step.against ? direct.againstIt : direct.forIt)++;
        }
        addLead(sink, facts, viewerName, groupWords, focused, direct, simple);
    }

    // ---- Where this claim stands (focus only) ---------------------------------
    // Its own outcome, then what has become of the claims for it and against
    // it, over the whole branch.
    if (focused && !facts.rootIsGroup) {
        const SubdebateScore score = ScoreFrom(fullDebateInfo, focus.top);
        if (score.touched()) {
            ui::Component stands = card("briefStands", "Where this claim stands");
            ComponentGenerator::addChild(&stands, text("briefStandsTop",
                "This claim is " + score.topWords() + ".",
                {{"color", "var(--text)"}, {"font-size", "14px"}, {"font-weight", "600"}, {"margin", "0"}}));
            ComponentGenerator::addChild(&stands, explainer("briefStandsNote",
                "What became of the claims on each side, everywhere under it. The bars are shares of each side, not a score.",
                kMuted, simple));
            addSide(&stands, "briefStandsFor", "Claims for it", score.forTopic);
            addSide(&stands, "briefStandsAgainst", "Claims against it", score.againstTopic);
            ComponentGenerator::addChild(sink, stands);
        }
    }

    // ---- Start here / Where the real argument is ------------------------------
    // From OneSided.h, the map's source too: the parts where the record runs
    // one way, most settled first, each with the reply that does the work;
    // then the parts still argued. Facts about the record, never a verdict.
    {
        const onesided::Lists lists = onesided::ListsOf(parts, tree, focused ? focus.top : 0);
        constexpr size_t kShown = 8;
        auto partLine = [&](const onesided::Part& p) {
            return (p.holder.empty() ? std::string() : p.holder + ": ") + sentenceOf(p.claimId);
        };
        if (!lists.startHere.empty()) {
            ui::Component start = card("briefStartHere", "Start here");
            css(&start, {{"border-left", "3px solid var(--settled)"}});
            ComponentGenerator::addChild(&start, explainer("briefStartHereNote",
                "Parts where every reply still waiting is on one side, and there is more to go on than who spoke "
                "last: a concession, a voice from the answered side's own camp agreeing, or figures from a "
                "peer-reviewed paper or a major assessment. Most settled first. This describes the record, not who is right.",
                kMuted, simple));
            size_t n = 0;
            for (const onesided::Part* p : lists.startHere) {
                if (n++ == kShown) break;
                const std::string sid = std::to_string(p->claimId);
                ui::Component item = ComponentGenerator::createContainer("briefStartItem_" + sid, "w-full", "", "", "", "", "", "");
                css(&item, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)},
                            {"padding", spacing::Pad(2, 0, 2, 3)}, {"border-left", "2px solid var(--line-strong)"}});
                ComponentGenerator::addChild(&item, text("briefStartLabel_" + sid,
                    "\xE2\x97\x86 " + p->label() + (p->waitingLine().empty() ? "" : " \xC2\xB7 " + p->waitingLine()),
                    {{"color", "var(--text)"}, {"font-size", "13px"}, {"font-weight", "650"}, {"margin", "0"}}));
                ComponentGenerator::addChild(&item, text("briefStartClaim_" + sid, partLine(*p), kBody));
                ComponentGenerator::addChild(&item, text("briefStartWhy_" + sid, onesided::Reason(*p), kMuted));
                if (p->decidingId > 0) {
                    ComponentGenerator::addChild(&item, text("briefStartKey_" + sid,
                        std::string(p->bothCamps ? "The other side\xE2\x80\x99s own words: " : "The key reply: ") +
                            (p->replier.empty() ? std::string() : p->replier + ", ") + quoted(sentenceOf(p->decidingId)),
                        {{"color", "var(--text-2)"}, {"font-size", "13.5px"}, {"line-height", "1.5"}, {"margin", "0"},
                         {"overflow-wrap", "anywhere"}}));
                    ui::Component buttons = row("briefStartButtons_" + sid);
                    css(&buttons, {{"justify-content", "flex-start"}});
                    ComponentGenerator::addChild(&buttons, smallButton("briefFocus_item_" + std::to_string(p->decidingId),
                        p->bothCamps ? "Read it" : "Read the key reply"));
                    ComponentGenerator::addChild(&buttons, smallButton("briefOpenClaim_" + std::to_string(p->decidingId), "Show on the map"));
                    ComponentGenerator::addChild(&item, buttons);
                }
                ComponentGenerator::addChild(&start, item);
            }
            if (lists.startHere.size() > kShown) {
                ComponentGenerator::addChild(&start, text("briefStartMore",
                    std::to_string(lists.startHere.size() - kShown) + " more, each marked on the map.", kMuted));
            }
            ComponentGenerator::addChild(sink, start);
        }
        if (!lists.argued.empty()) {
            ui::Component argued = card("briefArgued", "Where the real argument is");
            ComponentGenerator::addChild(&argued, explainer("briefArguedNote",
                "Parts with replies still waiting on both sides, then parts where one side has the last word and nothing more.",
                kMuted, simple));
            size_t n = 0;
            for (const onesided::Part* p : lists.argued) {
                if (n++ == kShown) break;
                const std::string sid = std::to_string(p->claimId);
                ui::Component item = ComponentGenerator::createContainer("briefArguedItem_" + sid, "w-full", "", "", "", "", "", "");
                css(&item, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)},
                            {"padding", spacing::Pad(2, 0, 2, 3)}, {"border-left", "2px solid var(--line-strong)"}});
                ComponentGenerator::addChild(&item, text("briefArguedLabel_" + sid, p->label(),
                    {{"color", "var(--text)"}, {"font-size", "13px"}, {"font-weight", "650"}, {"margin", "0"}}));
                ComponentGenerator::addChild(&item, text("briefArguedClaim_" + sid, partLine(*p), kBody));
                ComponentGenerator::addChild(&item, text("briefArguedWhy_" + sid, onesided::Reason(*p), kMuted));
                if (!focused || p->claimId != focus.top) {
                    ComponentGenerator::addChild(&item, smallButton("briefFocus_item_" + sid, "Read this part"));
                }
                ComponentGenerator::addChild(&argued, item);
            }
            if (lists.argued.size() > kShown) {
                ComponentGenerator::addChild(&argued, text("briefArguedMore",
                    std::to_string(lists.argued.size() - kShown) + " more.", kMuted));
            }
            ComponentGenerator::addChild(sink, argued);
        }
    }

    // ---- Common ground ----------------------------------------------------------
    // First after the state of play: what a newcomer can take as settled
    // between the camps before reading what is disputed. Left out when there
    // is none.
    if (!agreements.empty() || !facts.commonGround.empty()) {
        ui::Component common = card("briefCommon", "Common ground");
        auto names = [](const std::set<std::string>& who) {
            std::string out;
            for (const std::string& n : who) out += (out.empty() ? "" : ", ") + n;
            return out;
        };
        if (!agreements.empty()) {
            ComponentGenerator::addChild(&common, explainer("briefCommonNote",
                "Points that voices from both camps, the mainstream and the skeptics, hold in their own words. "
                "Camps are as the case states them, never guessed; neutral voices count for neither. One voice "
                "disputing a point is named; two or more make it a dispute, not common ground.", kMuted, simple));
            for (const auto& [claimId, a] : agreements) {
                const std::string sid = std::to_string(claimId);
                ComponentGenerator::addChild(&common, text("briefCommon_" + sid, "\xE2\x80\xA2 " + a.sentence, kBody));
                ComponentGenerator::addChild(&common, text("briefCommonWho_" + sid,
                    a.words() + ". Mainstream: " + names(a.mainstream) + ". Skeptics: " + names(a.skeptic) + ".", kMuted));
            }
        } else {
            for (const DebateBrief::Move& m : facts.commonGround) {
                ComponentGenerator::addChild(&common, text("briefCommon_" + std::to_string(m.claimId),
                    "\xE2\x80\xA2 " + m.text, kBody));
            }
        }
        ComponentGenerator::addChild(sink, common);
    }

    // ---- What readers agree with most --------------------------------------------
    // Signed-in readers' own Agree / Disagree marks, as counts. A share from one
    // or two votes says little, so a claim is listed from kMinVotes on. Left
    // out until one has.
    {
        constexpr int kMinVotes = 3;
        constexpr size_t kShown = 5;
        std::map<int, const DebateBrief::Move*> byId;
        for (const DebateBrief::Move& m : facts.timeline) byId[m.claimId] = &m;
        struct Row { int id; int agree; int disagree; };
        std::vector<Row> rows;
        for (int i = 0; i < fullDebateInfo.vote_claim_ids_size(); ++i) {
            const int id = fullDebateInfo.vote_claim_ids(i);
            const int agree = fullDebateInfo.vote_agree(i);
            const int disagree = fullDebateInfo.vote_disagree(i);
            if (byId.count(id) && agree + disagree >= kMinVotes) rows.push_back({id, agree, disagree});
        }
        // Highest share agreeing first (compared without dividing), then most votes.
        std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
            const long lhs = static_cast<long>(a.agree) * (b.agree + b.disagree);
            const long rhs = static_cast<long>(b.agree) * (a.agree + a.disagree);
            if (lhs != rhs) return lhs > rhs;
            return a.agree + a.disagree > b.agree + b.disagree;
        });

        if (!rows.empty()) {
            ui::Component readers = card("briefReaders", "What readers agree with most");
            ComponentGenerator::addChild(&readers, explainer("briefReadersNote",
                "Signed-in readers can mark any claim Agree or Disagree. A claim shows here once it has " +
                std::to_string(kMinVotes) + " votes. Counts only, never names; this is readers' opinion, "
                "not what the debaters have shown.", kMuted, simple));
            for (size_t i = 0; i < rows.size() && i < kShown; ++i) {
                const Row& r = rows[i];
                const int total = r.agree + r.disagree;
                const std::string sid = std::to_string(r.id);
                ui::Component line = row("briefReadersRow_" + sid);
                const DebateBrief::Move& m = *byId.at(r.id);
                ComponentGenerator::addChild(&line, text("briefReadersClaim_" + sid,
                    std::to_string((r.agree * 100 + total / 2) / total) + "% agree (" + std::to_string(r.agree) + " of " +
                    std::to_string(total) + "): " + m.text + (m.who.empty() ? "" : " \xE2\x80\x94 " + m.who), kBody));
                ComponentGenerator::addChild(&line, smallButton("briefOpenClaim_" + sid, "Open in debate"));
                ComponentGenerator::addChild(&readers, line);
            }
            ComponentGenerator::addChild(sink, readers);
        }
    }

    // ---- Subdebates ----------------------------------------------------------------
    if (facts.rootIsGroup && !facts.subdebates.empty()) {
        ui::Component subdebates = card("briefSubdebates", "Subdebates");
        ComponentGenerator::addChild(&subdebates, explainer("briefSubdebatesNote",
            "What has become of each side's claims. Green: defended, so every challenge to it was answered. Red: being challenged, solid where nobody has replied at all, pale where a reply was itself challenged. Pink: conceded, the only way a claim is defeated. Grey: never challenged. A subdebate is won only when its own claim is conceded; until then it is open, however many challenges are still waiting for a reply. This shows who has been answered, not who is right.",
            {{"color", "var(--text-3)"}, {"font-size", "12.5px"}, {"line-height", "1.4"}, {"margin", spacing::Pad(0, 0, 2, 0)}}, simple));

        const std::map<int, SubdebateScore> scores = scoresOf();
        auto rankOf = [&](const DebateBrief::Subdebate& sub) {
            auto score = scores.find(sub.claimId);
            return score == scores.end() ? 4 : score->second.rank();
        };
        auto openOf = [&](const DebateBrief::Subdebate& sub) {
            auto score = scores.find(sub.claimId);
            return score == scores.end() ? 0 : score->second.unansweredChallenges;
        };
        std::vector<DebateBrief::Subdebate> rows = facts.subdebates;
        std::stable_sort(rows.begin(), rows.end(), [&](const DebateBrief::Subdebate& a, const DebateBrief::Subdebate& b) {
            if (rankOf(a) != rankOf(b)) return rankOf(a) < rankOf(b);
            return openOf(a) > openOf(b);
        });

        for (const DebateBrief::Subdebate& sub : rows) {
            const std::string id = "briefSubdebate_" + std::to_string(sub.claimId);
            ComponentGenerator::addChild(&subdebates, text(id, std::string(sub.against ? "Against, " : "For, ") + sub.who + ": " + sub.text, kBody));
            auto score = scores.find(sub.claimId);
            if (score != scores.end()) {
                const SubdebateScore& s = score->second;
                const std::string conceder = s.concederId > 0 ? nameOf(s.concederId) : std::string();
                ComponentGenerator::addChild(&subdebates, text(id + "Score",
                    !conceder.empty() ? "Conceded by " + conceder + ", so the side " +
                                            (s.lead() > 0 ? "for the topic" : "against it") + " wins."
                        : s.top == ClaimOutcome::Conceded || !s.touched() ? s.label() + "."
                        : s.label() + ". Its own claim is " + s.topWords() + ".",
                    {{"color", "var(--text)"}, {"font-size", "13px"}, {"font-weight", "600"}, {"margin", "0"}}));
                addSide(&subdebates, id + "For", "Claims for the topic", s.forTopic);
                addSide(&subdebates, id + "Against", "Claims against it", s.againstTopic);
            }
            ui::Component footer = row(id + "Footer");
            css(&footer, {{"margin", spacing::Pad(0, 0, 2, 0)}});
            const bool waiting = !sub.waitingOn.empty();
            ComponentGenerator::addChild(&footer, text(id + "State",
                waiting ? hasOrHave(sub.waitingOn) + (sub.repliedBelow ? " not replied directly." : " not replied yet.") : "Nothing waiting for a reply.",
                {{"color", waiting ? "var(--open)" : "var(--settled)"}, {"font-size", "13px"}, {"margin", "0"}}));
            if (branch::HasAnythingUnder(tree, sub.claimId)) {
                ComponentGenerator::addChild(&footer, smallButton("briefFocus_sub_" + std::to_string(sub.claimId), "Read this subdebate"));
            }
            ComponentGenerator::addChild(&subdebates, footer);
        }
        ComponentGenerator::addChild(sink, subdebates);
    }

    // ---- The exchange under the focus ----------------------------------------
    // Its direct replies, then down each for as long as it runs as one line;
    // where it branches, or past the cap, a fold that opens that part on its
    // own. Everything above already counted the whole branch.
    if (focused && !facts.rootIsGroup) {
        const std::vector<branch::Row> rows = branch::Unfold(tree, focus.top, unfoldCap(), showAll);
        if (!rows.empty()) {
            ui::Component exchange = card("briefFocusTree", "The exchange");
            std::map<int, bool> isChallenge;
            bool anyFolded = false;
            for (const branch::Row& r : rows) {
                const branch::Step& s = r.step;
                const std::string sid = std::to_string(s.claimId);
                const std::string who = voiceOf(s.claimId) == viewerName && !viewerName.empty() ? "You" : voiceOf(s.claimId);
                std::string lead;
                if (r.depth == 1) {
                    lead = bases::Restates(s.basis) ? "Said the same"
                         : s.against ? (s.againstItsStep ? "Against the step from this claim, not the claim" : s.againstReasoning ? "Against the reasoning for this claim" : "Against this claim")
                         : "For this claim";
                    lead += who.empty() ? ": " : ", " + who + ": ";
                } else {
                    const std::string verb = bases::Restates(s.basis) ? " said the same"
                                           : s.against ? (s.againstItsStep ? " challenged the step, not the claim" : s.againstReasoning ? " challenged the reasoning" : " replied")
                                           : " gave a reason for it";
                    lead = (who.empty() ? std::string("Someone") : who) + verb + ": ";
                }
                const bool picked = s.claimId == focus.highlight;
                ui::Component item = ComponentGenerator::createContainer("briefFocusItem_" + sid, "w-full", "", "", "", "", "", "");
                css(&item, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)},
                            {"margin-left", std::to_string((r.depth - 1) * 18) + "px"},
                            {"border-left", picked ? "3px solid var(--accent)" : std::string("2px solid ") +
                                (s.against ? "var(--open)" : "var(--line-strong)")},
                            {"padding", "2px 0 2px 12px"}});
                // The line itself is the way in: a claim with something under
                // it becomes the focus; one with nothing under it opens inside
                // its parent's focus, picked out.
                ui::Component line = ComponentGenerator::createButton(
                    "briefFocus_item_" + sid, lead + sentenceOf(s.claimId), "", "", "", "", "", "", "");
                css(&line, {{"background", "none"}, {"border", "none"}, {"padding", "0"}, {"margin", "0"},
                            {"color", s.against ? "var(--text)" : "#c7d2fe"}, {"font-size", "14px"},
                            {"line-height", "1.5"}, {"text-align", "left"}, {"justify-content", "flex-start"}, {"white-space", "normal"},
                            {"overflow-wrap", "anywhere"}, {"height", "auto"}, {"min-width", "0"},
                            {"max-width", "100%"}, {"cursor", "pointer"}, {"font-weight", "400"}});
                ComponentGenerator::addAttribute(&line, "title", "Read this claim's part of the debate");
                ComponentGenerator::addChild(&item, line);
                // Who said it, where, and what it refers to: the claim's own
                // description, so a line that names something is never left bare.
                const std::string about = descriptionOf(s.claimId);
                if (!about.empty()) {
                    ComponentGenerator::addChild(&item, explainer("briefFocusAbout_" + sid, about,
                        {{"color", "var(--text-2)"}, {"font-size", "12.5px"}, {"line-height", "1.5"},
                         {"margin", "0"}, {"overflow-wrap", "anywhere"}}, simple));
                }
                if (picked) {
                    ComponentGenerator::addChild(&item, text("briefFocusPicked_" + sid, "The claim you opened.",
                        {{"color", "var(--accent)"}, {"font-size", "12.5px"}, {"margin", "0"}}));
                }
                if (r.folded > 0) {
                    anyFolded = true;
                    ComponentGenerator::addChild(&item, smallButton("briefFocus_fold_" + sid,
                        std::to_string(r.folded) + " more under this \xE2\x80\x94 open it"));
                }
                ComponentGenerator::addChild(&exchange, item);
            }
            const int all = static_cast<int>(inBranch.size()) - 1;
            if (anyFolded) {
                ComponentGenerator::addChild(&exchange, smallButton("briefFocusShowAll",
                    "Show everything under this (" + std::to_string(all) + " claims)"));
            } else if (showAll && all > static_cast<int>(branch::Unfold(tree, focus.top, unfoldCap(), false).size())) {
                ComponentGenerator::addChild(&exchange, smallButton("briefFocus_refold_" + std::to_string(focus.top),
                    "Fold it back"));
            }
            ComponentGenerator::addChild(&column, exchange);
        }
    }

    // ---- Sides (whole debate) ------------------------------------------------------
    // Who said where they stand on the main claim. Anyone else who took part
    // is placed by what they replied to, never given a side they didn't state.
    if (!focused && !facts.rootIsGroup) {
        // What each person's first challenge answered: the main claim, or
        // someone's reply.
        std::map<std::string, int> firstAnswered;
        for (const DebateBrief::Site& site : facts.sites) {
            int previous = site.targetClaimId;
            for (const DebateBrief::Move& m : site.moves) {
                if (m.challenge && !firstAnswered.count(m.who)) {
                    auto up = tree.parentOf.find(m.claimId);
                    firstAnswered[m.who] = up == tree.parentOf.end() ? previous : up->second;
                }
                previous = m.claimId;
            }
        }
        ordered::NameSet trueSet, falseSet, tookPart;
        int evidenceOnly = 0;
        for (const DebateBrief::Stance& s : facts.stances) {
            if (s.status == debate::TRUE_CLAIM) trueSet.insert(s.who);
            else if (s.status == debate::FALSE_CLAIM) falseSet.insert(s.who);
            else if (firstAnswered.count(s.who)) tookPart.insert(s.who);
            else if (s.who != viewerName) ++evidenceOnly;
        }
        auto joined = [&](const ordered::NameSet& names) {
            std::string out;
            for (const std::string& who : names) {
                if (!out.empty()) out += ", ";
                out += who == viewerName ? "you" : who;
            }
            return out;
        };
        std::string partWords;
        for (const std::string& who : tookPart) {
            const int answered = firstAnswered.at(who);
            const std::string whose = voiceOf(answered);
            const std::string what = answered == facts.rootClaimId ? "challenged the main claim"
                                   : "replied to " + (whose.empty() ? std::string("a claim") : whose == who ? "their own claim" : whose);
            partWords += (partWords.empty() ? "" : "; ") + (who == viewerName ? std::string("you") : who) + ", who " + what;
        }
        const std::string trueNames = joined(trueSet);
        const std::string falseNames = joined(falseSet);
        if (!trueNames.empty() || !falseNames.empty() || !partWords.empty()) {
            ui::Component sides = card("briefSides", "Who is in it");
            auto line = [&](const std::string& id, const std::string& label, const std::string& names, const std::string& color) {
                if (names.empty()) return;
                ui::Component r = ComponentGenerator::createContainer(id, "", "", "", "", "", "", "");
                css(&r, {{"display", "flex"}, {"flex-direction", "row"}, {"gap", spacing::Step(2)}, {"align-items", "baseline"}, {"flex-wrap", "wrap"}});
                ComponentGenerator::addChild(&r, text(id + "Label", label,
                    {{"color", color}, {"font-size", "13px"}, {"font-weight", "500"}, {"margin", "0"}, {"min-width", "8rem"}}));
                ComponentGenerator::addChild(&r, text(id + "Names", names + ".", kBody));
                ComponentGenerator::addChild(&sides, r);
            };
            line("briefSidesTrue", "Say it is true:", trueNames, "var(--settled)");
            line("briefSidesFalse", "Say it is false:", falseNames, "var(--open)");
            line("briefSidesPart", "Also taking part:", partWords, "var(--text-3)");
            if (evidenceOnly > 0) {
                ComponentGenerator::addChild(&sides, text("briefSidesEvidenceOnly",
                    std::to_string(evidenceOnly) + (evidenceOnly == 1 ? " other voice is" : " other voices are") +
                        " quoted only as sources of evidence.",
                    kMuted));
            }
            ComponentGenerator::addChild(sink, sides);
        }
    }

    // ---- The exchanges (whole debate) --------------------------------------------
    if (!focused && !facts.sites.empty()) {
        ui::Component heading = ComponentGenerator::createContainer("briefSitesHeading", "w-full", "", "", "", "", "", "");
        css(&heading, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)}, {"margin-top", spacing::Step(2)}});
        ComponentGenerator::addChild(&heading, text("briefSitesCaption", "The exchanges", kCaption));
        ComponentGenerator::addChild(&heading, explainer("briefSitesIntro",
            "Each disagreement as the back-and-forth it was. An orange dot means someone has not replied yet.", kMuted, simple));
        ComponentGenerator::addChild(sink, heading);

        // Where to start: the nearest exchange still waiting on someone.
        int startHere = 0;
        for (const DebateBrief::Site& s : facts.sites) {
            if (!s.waitingOn.empty()) { startHere = s.id; break; }
        }
        int number = 0;
        for (const DebateBrief::Site& site : facts.sites) {
            ++number;
            const std::string sid = std::to_string(site.id);
            ui::Component block = card("briefSite_" + sid, "");
            if (site.id == startHere) css(&block, {{"border-left", "3px solid var(--open)"}});

            const std::string name = site.moves.empty() ? std::string() : site.moves.front().text;
            ComponentGenerator::addChild(&block, text("briefSiteName_" + sid, std::to_string(number) + ". " + name,
                {{"color", "var(--text)"}, {"font-size", "15px"}, {"font-weight", "600"}, {"line-height", "1.4"}, {"margin", "0"}}));
            if (site.id == startHere && facts.sites.size() > 1) {
                ComponentGenerator::addChild(&block, text("briefSiteHinge_" + sid,
                    "Start here: the exchange nearest the main claim that is still waiting for a reply.",
                    {{"color", "var(--warn)"}, {"font-size", "13px"}, {"font-weight", "400"}, {"margin", "0"}}));
            }

            // The exchange. The first line is the claim; then each challenge
            // to it, and each reply to a challenge.
            ui::Component exchange = ComponentGenerator::createContainer("briefSiteMoves_" + sid, "w-full", "", "", "", "", "", "");
            css(&exchange, {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)},
                            {"border-left", "2px solid var(--line-strong)"}, {"padding-left", spacing::Step(3)}});
            // Each move keyed by its claim (unique within a site: a challenge
            // is placed once), not its position, so a reply added mid-site
            // does not renumber the moves after it.
            for (const DebateBrief::Move& m : site.moves) {
                std::string verb;
                if (m.challenge) {
                    verb = m.reply ? " replied"
                         : m.againstReasoning ? " challenged the reasoning" : " challenged";
                }
                const std::string who = (m.who == viewerName ? "You" : m.who);
                ComponentGenerator::addChild(&exchange, text(
                    "briefSiteMove_" + sid + "_" + std::to_string(m.claimId),
                    who + verb + ": " + m.text,
                    {{"color", m.challenge ? "var(--text)" : "#c7d2fe"}, {"font-size", "13.5px"},
                     {"line-height", "1.5"}, {"margin", "0"}, {"overflow-wrap", "anywhere"}}));
            }
            ComponentGenerator::addChild(&block, exchange);
            if (site.id != facts.rootClaimId) conclusionBox("briefSiteConclusion_" + sid, site.id, &block);

            // The dot, and one sentence: who it is waiting on, as the reader
            // is told it (the voice whose claim the last reply answers).
            std::string dotWords, dotColor;
            if (!site.waitingOn.empty()) {
                dotWords = (site.waitingOn == viewerName ? std::string("You have") : hasOrHave(site.waitingOn)) +
                           (site.repliedBelow ? " not replied directly." : " not replied yet.");
                dotColor = "var(--open)";
            } else if (site.outcome.find("conceded") != std::string::npos) {
                dotWords = site.outcome + ".";
                dotColor = "var(--text-3)";
            } else {
                dotWords = "Answered.";
                dotColor = "var(--settled)";
            }
            ui::Component footer = row("briefSiteFooter_" + sid);
            ui::Component status = ComponentGenerator::createContainer("briefSiteStatusLine_" + sid, "", "", "", "", "", "", "");
            css(&status, {{"display", "flex"}, {"flex-direction", "row"}, {"align-items", "center"}, {"gap", spacing::Step(2)}});
            ComponentGenerator::addChild(&status, dot("briefSiteDot_" + sid, dotColor));
            ComponentGenerator::addChild(&status, text("briefSiteStatus_" + sid, dotWords,
                {{"color", dotColor}, {"font-size", "14px"}, {"font-weight", "500"}, {"margin", "0"}}));
            ComponentGenerator::addChild(&footer, status);
            ui::Component buttons = ComponentGenerator::createContainer("briefSiteButtons_" + sid, "", "", "", "", "", "", "");
            css(&buttons, {{"display", "flex"}, {"flex-direction", "row"}, {"gap", spacing::Step(2)}});
            if (site.id != facts.rootClaimId) {
                ComponentGenerator::addChild(&buttons, smallButton("briefFocus_site_" + sid, "Read this on its own"));
            }
            const int jumpTo = site.moves.empty() ? site.targetClaimId : site.moves.back().claimId;
            ComponentGenerator::addChild(&buttons, smallButton("briefOpenClaim_" + std::to_string(jumpTo), "Open in debate"));
            ComponentGenerator::addChild(&footer, buttons);
            ComponentGenerator::addChild(&block, footer);

            ComponentGenerator::addChild(sink, block);
        }
    }

    // ---- Who has not replied yet (whole debate) ------------------------------
    // The same list as the Debate tab's panel (DebateBrief::WaitingOn): the
    // voice each unanswered last reply answers, and the viewer's own.
    if (!focused) {
        const std::map<std::string, std::vector<int>> waitingOn = DebateBrief::WaitingOn(facts, viewerName);
        if (!waitingOn.empty()) {
            ui::Component owed = card("briefOwed", "Who has not replied yet");
            std::vector<std::string> order;
            if (waitingOn.count(viewerName)) order.push_back(viewerName);
            for (const std::string& holder : ordered::SortedNames(waitingOn)) {
                if (holder != viewerName) order.push_back(holder);
            }
            for (const std::string& holder : order) {
                const auto& list = waitingOn.at(holder);
                const bool isViewer = holder == viewerName;
                ComponentGenerator::addChild(&owed, text("briefOwedWho_" + holder,
                    (isViewer ? "You" : holder) + ": " + std::to_string(list.size()) +
                        (list.size() == 1 ? " reply waiting" : " replies waiting") + (isViewer ? " for your answer" : ""),
                    {{"color", isViewer ? "var(--open)" : "var(--text)"}, {"font-size", "14px"}, {"font-weight", "500"}, {"margin", "0"}}));
                for (int id : list) {
                    const std::string cid = std::to_string(id);
                    const std::string by = voiceOf(id);
                    ui::Component r = row("briefOwedRow_" + holder + "_" + cid);
                    css(&r, {{"padding-left", spacing::Step(3)}});
                    ComponentGenerator::addChild(&r, text("briefOwedItem_" + holder + "_" + cid,
                        "\xE2\x80\xA2 " + (by.empty() ? std::string() : by + ": ") + sentenceOf(id) +
                            DebateBrief::WaitingNote(facts, holder, id), kBody));
                    if (isViewer) ComponentGenerator::addChild(&r, smallButton("briefOpenClaim_" + cid, "Answer it"));
                    ComponentGenerator::addChild(&owed, r);
                }
            }
            ComponentGenerator::addChild(sink, owed);
        }
    }

    // ---- How it got here (whole debate) ----------------------------------------
    if (!focused && !facts.timeline.empty()) {
        ui::Component timeline = card("briefTimeline", "How it got here");
        int n = 0;
        for (const DebateBrief::Move& m : facts.timeline) {
            ++n;
            const std::string who = m.who == viewerName ? "You" : m.who;
            ComponentGenerator::addChild(&timeline, text("briefTimeline_" + std::to_string(m.claimId),
                std::to_string(n) + ". " + who + (m.challenge ? " challenged: " : " claimed: ") + m.text,
                {{"color", m.challenge ? "var(--text-2)" : "#c7d2fe"}, {"font-size", "13.5px"},
                 {"line-height", "1.5"}, {"margin", "0"}, {"overflow-wrap", "anywhere"}}));
        }
        ComponentGenerator::addChild(sink, timeline);
    }

    // ---- Sources ------------------------------------------------------------------
    if (!facts.sources.empty()) {
        ui::Component sources = card("briefSources", "Sources");
        int n = 0;
        for (const std::string& url : facts.sources) {
            ui::Component link = text("briefSource_" + std::to_string(n++), url,
                {{"color", "var(--accent)"}, {"font-size", "13px"}, {"margin", "0"}, {"overflow-wrap", "anywhere"},
                 {"text-decoration", "underline"}});
            ComponentGenerator::addAttribute(&link, "data-href", url);
            ComponentGenerator::addChild(&sources, link);
        }
        ComponentGenerator::addChild(sink, sources);
    }

    // The simple layout's fold, last.
    if (simple && (more.children_size() > 0)) ComponentGenerator::addChild(&column, more);

    // A quiet way to say what's confusing here: the feedback form opens over
    // the page (LayoutGenerator), which it notes as where it came from.
    {
        ui::Component foot = ComponentGenerator::createContainer("briefFeedbackFoot", "", "", "", "", "", "", "");
        css(&foot, {{"display", "flex"}, {"flex-direction", "row"}, {"justify-content", "center"},
                    {"margin-top", spacing::Step(4)}});
        ui::Component link = ComponentGenerator::createButton("openFeedback_brief", "Confusing or broken? Send feedback",
                                                             "", "", "", "", "", "", "text-xs");
        css(&link, {{"background", "transparent"}, {"border", "none"}, {"padding", "0"},
                    {"color", "var(--text-3)"}, {"font-size", "12px"}, {"cursor", "pointer"}});
        ComponentGenerator::addChild(&foot, link);
        ComponentGenerator::addChild(&column, foot);
    }

    ComponentGenerator::addChild(&contentRow, column);

    // The chat beside the brief, so "explain site 3" is one question away here too.
    int currentClaimId = fullDebateInfo.viewer_current_claim_id();
    if (focused) currentClaimId = focus.highlight > 0 ? focus.highlight : focus.top;
    if (currentClaimId <= 0 || collectionProto.claims_by_id().find(currentClaimId) == collectionProto.claims_by_id().end()) {
        currentClaimId = facts.rootClaimId;
    }
    if (ai_availability::EnabledFor(viewerUser.username())) {
        ComponentGenerator::addChild(&contentRow, StepView::BuildChatColumn(viewerUser, currentClaimId, collectionProto));
    }
    ComponentGenerator::addChild(&container, contentRow);

    ui::Component* root = page.add_components();
    root->CopyFrom(container);
    return page;
}
