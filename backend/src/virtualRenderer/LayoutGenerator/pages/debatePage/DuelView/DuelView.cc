#include "DuelView.h"

#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../../../ComponentGenerator.h"
#include "../../../../../utils/Duel.h"

namespace {

using Rules = std::vector<std::pair<std::string, std::string>>;
using debate::DuelState;
using debate::DuelTurn;

void css(ui::Component* component, const Rules& rules) {
    for (const auto& rule : rules) (*component->mutable_css())[rule.first] = rule.second;
}

ui::Component text(const std::string& id, const std::string& words, const Rules& rules) {
    ui::Component c = ComponentGenerator::createText(id, words, "", "", "", "");
    css(&c, rules);
    css(&c, {{"overflow-wrap", "anywhere"}});
    return c;
}

ui::Component box(const std::string& id, const Rules& rules) {
    ui::Component c = ComponentGenerator::createContainer(id, "w-full", "", "", "", "", "", "");
    css(&c, rules);
    return c;
}

const Rules kCaption = {{"color", "var(--text-3)"}, {"font-size", "12px"}, {"font-weight", "600"},
                        {"letter-spacing", "0.06em"}, {"text-transform", "uppercase"}, {"margin", "0"}};
const Rules kBody = {{"color", "var(--text-2)"}, {"font-size", "14px"}, {"font-weight", "400"},
                     {"line-height", "1.55"}, {"margin", "0"}};
const Rules kMuted = {{"color", "var(--text-3)"}, {"font-size", "13px"}, {"font-weight", "400"},
                      {"line-height", "1.5"}, {"margin", "0"}};
const Rules kClaim = {{"color", "var(--text)"}, {"font-size", "16px"}, {"font-weight", "500"},
                      {"line-height", "1.45"}, {"margin", "0"}};
const Rules kHeadline = {{"color", "var(--text)"}, {"font-size", "19px"}, {"font-weight", "650"},
                         {"line-height", "1.35"}, {"margin", "0"}};

ui::Component card(const std::string& id, const std::string& caption, const std::string& edge = "") {
    ui::Component c = box(id, {
        {"display", "flex"}, {"flex-direction", "column"}, {"align-items", "stretch"}, {"gap", "10px"},
        {"background", "var(--panel)"}, {"border-radius", "var(--radius)"}, {"padding", "16px 18px"},
        {"border-top", "1px solid var(--line)"}, {"border-right", "1px solid var(--line)"},
        {"border-bottom", "1px solid var(--line)"},
        {"border-left", edge.empty() ? "1px solid var(--line)" : "3px solid " + edge},
    });
    if (!caption.empty()) ComponentGenerator::addChild(&c, text(id + "Caption", caption, kCaption));
    return c;
}

ui::Component button(const std::string& id, const std::string& label, bool primary) {
    ui::Component b = ComponentGenerator::createButton(
        id, label, "", primary ? "bg-blue-600" : "bg-gray-700", "", "text-white", "px-4 py-2", "rounded-lg", "");
    css(&b, {{"align-self", "flex-start"}, {"white-space", "normal"}});
    return b;
}

ui::Component labelled(ui::Component field, const std::string& label) {
    field.set_text(label);
    return field;
}

std::string quoted(const std::string& words) { return "\xE2\x80\x9C" + words + "\xE2\x80\x9D"; }

bool isWebLink(const std::string& url) { return url.rfind("https://", 0) == 0 || url.rfind("http://", 0) == 0; }

// One page, for one viewer.
class Builder {
public:
    Builder(const moderator_to_vr::DuelPage& match, const debate::Collection& collection, const user::User& viewer)
        : match_(match), s_(match.state()), collection_(collection), viewer_(viewer),
          info_(viewer.engagement().debating_info()),
          key_(std::to_string(match.debate_id()) + "_" + std::to_string(match.state().turns_size())) {}

    void build(ui::Component* column) {
        ComponentGenerator::addChild(column, mainClaim());
        if (!info_.duel_notice().empty()) {
            ComponentGenerator::addChild(column, text("duelNotice", info_.duel_notice(),
                {{"color", "var(--warn)"}, {"font-size", "14px"}, {"font-weight", "500"}, {"margin", "0"}}));
        }
        switch (s_.phase()) {
            case DuelState::WAITING: waiting(column); break;
            case DuelState::OVER: over(column); break;
            default: active(column); break;
        }
        if (s_.turns_size() > 0) ComponentGenerator::addChild(column, history());
        if (s_.phase() == DuelState::ACTIVE) ComponentGenerator::addChild(column, rules("duelRules"));

        // The page asks again by itself only while it is somebody else's
        // move, so nothing the player is typing is ever redrawn under them.
        if (s_.phase() != DuelState::OVER && !yourTurn() && !match_.invited()) {
            ui::Component marker = ComponentGenerator::createContainer("duelPending", "", "", "", "", "", "", "");
            css(&marker, {{"display", "none"}});
            ComponentGenerator::addChild(column, marker);
        }
    }

private:
    const moderator_to_vr::DuelPage& match_;
    const DuelState& s_;
    const debate::Collection& collection_;
    const user::User& viewer_;
    const user_engagement::DebatingInfo& info_;
    const std::string key_;  // <debate>_<turns played>: which turn a press is for

    bool yourTurn() const { return s_.turn_user_id() > 0 && s_.turn_user_id() == viewer_.user_id(); }

    const debate::Claim* claim(int id) const {
        auto it = collection_.claims_by_id().find(id);
        return it == collection_.claims_by_id().end() ? nullptr : &it->second;
    }
    std::string words(int claimId) const {
        const debate::Claim* c = claim(claimId);
        return c == nullptr ? std::string() : c->sentence();
    }
    std::string name(int userId) const {
        return userId == s_.defender_id() ? match_.defender_name() : match_.attacker_name();
    }
    // The number a challenge has in the list of what was said.
    int numberOf(int claimId) const {
        for (int i = 0; i < s_.turns_size(); ++i) {
            if (s_.turns(i).claim_id() == claimId && claimId > 0) return i + 1;
        }
        return 0;
    }
    std::string refer(int claimId) const {
        const int n = numberOf(claimId);
        return n > 0 ? "number " + std::to_string(n) : std::string("the main claim");
    }
    std::string timeLeft() const { return duel::TimeLeft(s_.deadline() - match_.now()) + " left"; }

    ui::Component mainClaim() const {
        ui::Component c = card("duelMain", "1v1 match");
        ComponentGenerator::addChild(&c, text("duelMainClaim", words(s_.main_claim_id()),
            {{"color", "var(--text)"}, {"font-size", "23px"}, {"font-weight", "650"}, {"line-height", "1.3"},
             {"letter-spacing", "-0.01em"}, {"margin", "0"}}));
        ComponentGenerator::addChild(&c, text("duelPlayers",
            match_.defender_name() + " defends this claim. " +
                (s_.attacker_id() > 0 ? match_.attacker_name() + " attacks it." : std::string("Nobody has joined to attack it yet.")),
            kBody));
        return c;
    }

    static ui::Component rules(const std::string& id) {
        ui::Component c = card(id, "The rules");
        const std::string hours = duel::TimeLeft(duel::AnswerSeconds());
        const std::vector<std::string> lines = {
            "The attacker challenges the main claim. After that, whoever is challenged has to answer before anything else happens.",
            "To answer, challenge it back, say it doesn't count against your claim, or concede it.",
            "You have " + hours + " for each move. If you don't move in time, the match ends with \xE2\x80\x9C" "didn't answer\xE2\x80\x9D.",
            "Conceding settles only that exchange. The match ends when the main claim is conceded, the attacker has no further challenge, or someone doesn't answer.",
            "Nothing can be edited or deleted once the match has started. The page says how it ended, not who was right.",
        };
        int i = 0;
        for (const std::string& line : lines) {
            ComponentGenerator::addChild(&c, text(id + std::to_string(i++), line, kBody));
        }
        return c;
    }

    void waiting(ui::Component* column) const {
        if (viewer_.user_id() == s_.defender_id()) {
            ui::Component c = card("duelInvite", "Invite your opponent", "var(--accent)");
            ComponentGenerator::addChild(&c, text("duelInviteHow",
                "Send this link to the person you want to debate. The first person to accept it plays against you.", kBody));
            ui::Component link = text("duelInviteLink", "", {{"margin", "0"}});
            // The page knows its own address; the server only the path.
            ComponentGenerator::addAttribute(&link, "data-copy-path",
                "/debate/" + std::to_string(match_.debate_id()) + "?join=" + s_.invite_code());
            ComponentGenerator::addChild(&c, link);
            ComponentGenerator::addChild(&c, text("duelInviteClock",
                "No clock is running yet. It starts when they accept.", kMuted));
            ComponentGenerator::addChild(column, c);
        } else if (match_.invited()) {
            ui::Component c = card("duelAccept", "You're invited", "var(--accent)");
            ComponentGenerator::addChild(&c, text("duelAcceptHow",
                match_.defender_name() + " wants you to attack this claim. If you accept, you have " +
                    duel::TimeLeft(duel::AnswerSeconds()) + " to make the first challenge.", kBody));
            ComponentGenerator::addChild(&c, button("duelJoin_" + std::to_string(match_.debate_id()),
                                                    "Accept and play", true));
            ComponentGenerator::addChild(column, c);
        } else {
            ui::Component c = card("duelClosed", "Waiting for an opponent");
            ComponentGenerator::addChild(&c, text("duelClosedHow",
                "Only someone with " + match_.defender_name() + "'s invite link can join.", kBody));
            ComponentGenerator::addChild(column, c);
        }
        ComponentGenerator::addChild(column, rules("duelRules"));
    }

    void over(ui::Component* column) const {
        const bool late = s_.ending() == DuelState::DID_NOT_ANSWER;
        ui::Component c = card("duelResult", "Match over",
            late ? "var(--warn)" : s_.ending() == DuelState::MAIN_CLAIM_CONCEDED ? "var(--concede)" : "var(--accent)");
        ComponentGenerator::addChild(&c, text("duelResultLine", duel::EndingLine(s_, name(s_.ended_by())), kHeadline));
        std::string more;
        if (late) {
            const std::string owed = s_.turns(s_.turns_size() - 1).target_claim_id() > 0
                ? "The last challenge was left unanswered." : "It was their move and no challenge came.";
            more = owed + " That isn't a concession, and it doesn't show the claim is true or false.";
        } else if (s_.ending() == DuelState::NO_FURTHER_CHALLENGE) {
            more = "The main claim wasn't conceded. That doesn't prove it.";
        } else {
            more = "That is how the match ended. The page doesn't judge who was right.";
        }
        ComponentGenerator::addChild(&c, text("duelResultMore", more, kBody));
        ComponentGenerator::addChild(column, c);
    }

    // A claim with whatever its author put under it.
    void addClaim(ui::Component* parent, const std::string& id, int claimId) const {
        const debate::Claim* c = claim(claimId);
        if (c == nullptr) return;
        ComponentGenerator::addChild(parent, text(id, c->sentence(), kClaim));
        // "challenge claim" is what an empty description is stored as.
        if (!c->description().empty() && c->description() != "challenge claim") {
            ui::Component why = text(id + "Why", c->description(), kBody);
            css(&why, {{"white-space", "pre-line"}});
            ComponentGenerator::addChild(parent, why);
        }
        for (const auto& source : c->sources()) {
            if (!source.excerpt().empty()) {
                ui::Component quote = text(id + "Quote", quoted(source.excerpt()), kBody);
                css(&quote, {{"border-left", "2px solid var(--line-strong)"}, {"padding-left", "10px"}});
                ComponentGenerator::addChild(parent, quote);
            }
            if (isWebLink(source.url())) {
                ui::Component link = text(id + "Link", source.url(),
                    {{"color", "var(--accent)"}, {"font-size", "13px"}, {"font-weight", "400"}, {"margin", "0"}});
                ComponentGenerator::addAttribute(&link, "data-href", source.url());
                ComponentGenerator::addChild(parent, link);
            } else if (!source.url().empty()) {
                ComponentGenerator::addChild(parent, text(id + "Link", source.url(), kMuted));
            }
        }
    }

    void active(ui::Component* column) const {
        const DuelTurn* open = duel::OpenChallenge(s_);
        const bool mine = yourTurn();
        ui::Component c = card("duelTurn", mine ? "Your turn" : name(s_.turn_user_id()) + "'s turn",
                               mine ? "var(--accent)" : "");
        ComponentGenerator::addChild(&c, text("duelClock", timeLeft(),
            {{"color", "var(--warn)"}, {"font-size", "14px"}, {"font-weight", "600"}, {"margin", "0"}}));

        if (open == nullptr) {
            ComponentGenerator::addChild(&c, text("duelTask", mine
                ? "Nothing is open. Challenge the main claim, or end the match."
                : name(s_.turn_user_id()) + " has to challenge the main claim, or say they have no further challenge.",
                kBody));
        } else {
            const std::string target = quoted(words(open->target_claim_id()));
            const std::string how = open->kind() == DuelTurn::CHALLENGE_STEP
                ? " says this doesn't count, even if it's true: " : " challenges this claim: ";
            ComponentGenerator::addChild(&c, text("duelTask", name(open->actor_id()) + how + target, kBody));
            ui::Component challenge = box("duelOpen", {
                {"display", "flex"}, {"flex-direction", "column"}, {"gap", "8px"},
                {"background", "var(--challenge-soft)"}, {"border-left", "3px solid var(--challenge)"},
                {"border-radius", "var(--radius-sm)"}, {"padding", "12px 14px"},
            });
            addClaim(&challenge, "duelOpenClaim", open->claim_id());
            ComponentGenerator::addChild(&c, challenge);
        }
        if (mine) answer(&c, open);
        ComponentGenerator::addChild(column, c);
    }

    void choice(ui::Component* parent, const std::string& option, const std::string& label,
                const std::string& meaning, bool primary) const {
        ui::Component row = box("duelChoice_" + option, {
            {"display", "flex"}, {"flex-direction", "column"}, {"gap", "4px"}, {"margin-top", "4px"}});
        ComponentGenerator::addChild(&row, button("duelPick_" + option + "_" + key_, label, primary));
        ComponentGenerator::addChild(&row, text("duelChoiceMeaning_" + option, meaning, kMuted));
        ComponentGenerator::addChild(parent, row);
    }

    // What giving up `open`'s target leads to.
    std::string afterConceding(const DuelTurn& open) const {
        if (open.target_claim_id() == s_.main_claim_id()) return "That ends the match.";
        const DuelTurn* lost = duel::ChallengeBy(s_, open.target_claim_id());
        const int back = lost != nullptr ? lost->target_claim_id() : s_.main_claim_id();
        return back == s_.main_claim_id()
            ? "You can then challenge the main claim another way, or end the match."
            : "You then have to answer " + quoted(words(back)) + " another way.";
    }

    void answer(ui::Component* parent, const DuelTurn* open) const {
        const std::string pick = info_.duel_pick_turn() == s_.turns_size() ? info_.duel_pick() : std::string();
        if (pick == "claim" || (pick == "step" && open != nullptr)) {
            form(parent, pick, open);
            return;
        }
        if (pick == "concede" && open != nullptr) {
            const std::string target = quoted(words(open->target_claim_id()));
            const DuelTurn* against = duel::ChallengeBy(s_, open->target_claim_id());
            const std::string what = open->kind() == DuelTurn::CHALLENGE_STEP && against != nullptr
                ? "You accept that " + target + " doesn't count against " + quoted(words(against->target_claim_id())) +
                      ". You don't give up the claim itself."
                : "You give up your claim: " + target;
            ComponentGenerator::addChild(parent, text("duelConcedeWhat", what, kBody));
            ComponentGenerator::addChild(parent, text("duelConcedeThen", afterConceding(*open) + " This can't be undone.", kBody));
            confirm(parent, "duelConcede_" + key_, "Concede");
            return;
        }
        if (pick == "stop" && open == nullptr) {
            ComponentGenerator::addChild(parent, text("duelStopWhat",
                "This ends the match. It will say that " + name(viewer_.user_id()) +
                    " has no further challenge. This can't be undone.", kBody));
            confirm(parent, "duelStop_" + key_, "End the match");
            return;
        }
        if (open == nullptr) {
            choice(parent, "claim", "Challenge the main claim", "Say why it's wrong.", true);
            choice(parent, "stop", "No further challenge", "You have nothing more to say against it. Ends the match.", false);
            return;
        }
        choice(parent, "claim", "Challenge it back", "Say why this challenge is wrong.", true);
        choice(parent, "step", "It doesn't count", "It may be true, but it doesn't show what it's being used to show.", false);
        choice(parent, "concede", "Concede", afterConceding(*open), false);
    }

    void confirm(ui::Component* parent, const std::string& id, const std::string& label) const {
        ui::Component row = box(id + "Row", {{"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"}, {"gap", "8px"}});
        ComponentGenerator::addChild(&row, button(id, label, true));
        ComponentGenerator::addChild(&row, button("duelPick_back_" + key_, "Go back", false));
        ComponentGenerator::addChild(parent, row);
    }

    void form(ui::Component* parent, const std::string& pick, const DuelTurn* open) const {
        const bool step = pick == "step";
        const std::string against = quoted(words(duel::AnswerTarget(s_)));
        ComponentGenerator::addChild(parent, text("duelFormWhat",
            step ? "Say why this doesn't count against " + quoted(words(open->target_claim_id())) + ", even if it's true: " + against
                 : "Say why this is wrong: " + against, kBody));
        // Ids carry the turn, so one move's words never turn up in the next.
        const std::string tail = "_" + pick + "_" + key_;
        ComponentGenerator::addChild(parent, labelled(ComponentGenerator::createTextarea(
            "duelClaim" + tail, "One sentence", "", 2), step ? "Why it doesn't count" : "Your challenge"));
        ComponentGenerator::addChild(parent, labelled(ComponentGenerator::createTextarea(
            "duelWhy" + tail, "Your reasons, in a few sentences", "", 4), "Explain it (optional)"));
        ComponentGenerator::addChild(parent, labelled(ComponentGenerator::createInput(
            "duelLink" + tail, "https://", "", "bg-gray-900", "text-white", "border-gray-600", "p-3", "rounded",
            "w-full"), "Link to a source (optional)"));
        ComponentGenerator::addChild(parent, labelled(ComponentGenerator::createTextarea(
            "duelQuote" + tail, "The exact words from the source", "", 2), "Quote from it (optional)"));
        ComponentGenerator::addChild(parent, text("duelFormFinal", "You can't edit it after you send it.", kMuted));
        confirm(parent, "duelSend" + tail, "Send");
    }

    ui::Component history() const {
        ui::Component list = card("duelHistory", "What was said");
        std::set<int> given, dropped;  // claims conceded; claims whose step was conceded
        for (const DuelTurn& t : s_.turns()) {
            if (t.kind() == DuelTurn::CONCEDE) (t.on_step() ? dropped : given).insert(t.target_claim_id());
        }
        for (int i = 0; i < s_.turns_size(); ++i) {
            const DuelTurn& t = s_.turns(i);
            const std::string id = "duelTurn" + std::to_string(i + 1);
            const std::string who = name(t.actor_id());
            const std::string target = refer(t.target_claim_id());
            std::string line, color;
            switch (t.kind()) {
                case DuelTurn::CHALLENGE_CLAIM:
                    line = who + " challenged " + target;
                    color = "var(--challenge)";
                    break;
                case DuelTurn::CHALLENGE_STEP:
                    line = who + " said " + target + " doesn't count";
                    color = "var(--challenge)";
                    break;
                case DuelTurn::CONCEDE:
                    line = who + (t.on_step() ? " conceded that " + target + " doesn't count" : " conceded " + target);
                    color = "var(--concede)";
                    break;
                case DuelTurn::NO_MORE:
                    line = who + " had no further challenge";
                    color = "var(--accent)";
                    break;
                default:
                    line = who + " didn't answer" +
                           (t.target_claim_id() > 0 ? " " + target : std::string(" in time"));
                    color = "var(--warn)";
                    break;
            }
            ui::Component row = box(id, {
                {"display", "flex"}, {"flex-direction", "column"}, {"gap", "6px"},
                {"border-left", "3px solid " + color}, {"padding", "4px 0 4px 12px"}, {"margin-top", "4px"}});
            ComponentGenerator::addChild(&row, text(id + "Line", std::to_string(i + 1) + ". " + line,
                {{"color", color}, {"font-size", "13.5px"}, {"font-weight", "600"}, {"margin", "0"}}));
            if (t.claim_id() > 0) {
                addClaim(&row, id + "Claim", t.claim_id());
                const std::string state = given.count(t.claim_id()) ? "Conceded later"
                    : dropped.count(t.claim_id()) ? "Conceded later that it doesn't count"
                    : t.claim_id() == s_.open_claim_id() && s_.phase() == DuelState::ACTIVE ? "Waiting for an answer" : "";
                if (!state.empty()) ComponentGenerator::addChild(&row, text(id + "State", state, kMuted));
            }
            ComponentGenerator::addChild(&list, row);
        }
        return list;
    }
};

}  // namespace

ui::Page DuelView::GenerateDuelPage(const moderator_to_vr::DuelPage& match, const debate::Collection& collection,
                                    const user::User& viewer) {
    ui::Page page;
    page.set_page_id("debate");
    ui::Component main = ComponentGenerator::createContainer(
        "duelPage", "min-h-screen flex flex-col items-stretch", "bg-gray-900", "p-6", "", "", "", "gap-4");
    ComponentGenerator::addAttribute(&main, "data-layout", "document");
    ui::Component column = box("duelColumn", {
        {"display", "flex"}, {"flex-direction", "column"}, {"align-items", "stretch"}, {"gap", "14px"},
        {"max-width", "46rem"}});
    ComponentGenerator::addAttribute(&column, "data-region", "page");
    Builder(match, collection, viewer).build(&column);
    ui::Component content = ComponentGenerator::createContainer("duelContentRow", "w-full", "", "", "", "", "", "");
    ComponentGenerator::addChild(&content, column);
    ComponentGenerator::addChild(&main, content);
    *page.add_components() = main;
    return page;
}
