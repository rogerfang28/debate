#include "../../../../../utils/Spacing.h"
#include "DuelView.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../../../ComponentGenerator.h"
#include "../../../../../utils/Duel.h"

// A 1v1 match is the ordinary debate page (the Brief, and the Debate view
// with its outline and map), played with the ordinary buttons. This adds the
// match on top and nothing else:
//   * the match box under the tabs: the two players, whose turn it is, the
//     clock, what the player still has to answer, and their moves this turn
//     (each one shown on the debate or taken out); while nobody has accepted,
//     the match's settings;
//   * the turn panel, fixed in the corner (a bar along the bottom on a
//     phone): End turn, what stands in its way, and Concede debate;
//   * "Turn by turn" and "How a turn works", beside the argument;
//   * for the page itself (MarkMatch): which claims are the player's unsent
//     moves, and whether the viewer may change anything now.
// Nothing here judges who is right; the rules are utils/Duel.h.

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
const Rules kClaim = {{"color", "var(--text)"}, {"font-size", "15.5px"}, {"font-weight", "500"},
                      {"line-height", "1.45"}, {"margin", "0"}};
const Rules kHeadline = {{"color", "var(--text)"}, {"font-size", "18px"}, {"font-weight", "650"},
                         {"line-height", "1.35"}, {"margin", "0"}};
const Rules kWarn = {{"color", "var(--warn)"}, {"font-size", "14px"}, {"font-weight", "600"},
                     {"line-height", "1.5"}, {"margin", "0"}};
const Rules kLabel = {{"font-size", "12.5px"}, {"font-weight", "600"}, {"margin", "0"}};

ui::Component card(const std::string& id, const std::string& caption, const std::string& edge = "") {
    ui::Component c = box(id, {
        {"display", "flex"}, {"flex-direction", "column"}, {"align-items", "stretch"}, {"gap", spacing::Step(2)},
        {"background", "var(--panel)"}, {"border-radius", "var(--radius)"}, {"padding", spacing::Pad(4, 4)},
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

ui::Component small(const std::string& id, const std::string& label) {
    ui::Component b = ComponentGenerator::createButton(
        id, label, "", "bg-gray-700", "", "text-white", "px-3 py-1", "rounded-lg", "");
    css(&b, {{"white-space", "normal"}, {"font-size", "13px"}});
    return b;
}

ui::Component row(const std::string& id) {
    return box(id, {{"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"}, {"gap", spacing::Step(2)},
                    {"align-items", "center"}});
}

std::string quoted(const std::string& words) { return "\xE2\x80\x9C" + words + "\xE2\x80\x9D"; }

// The first words of a sentence, cut at a space, for a link to its card.
std::string shortened(const std::string& words, size_t most = 48) {
    if (words.size() <= most) return words;
    size_t cut = words.rfind(' ', most);
    if (cut == std::string::npos || cut < most / 2) {
        cut = most;
        while (cut > 0 && (static_cast<unsigned char>(words[cut]) & 0xC0) == 0x80) --cut;  // whole characters
    }
    return words.substr(0, cut) + "\xE2\x80\xA6";
}

std::string plural(int n, const std::string& one, const std::string& many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

// Where the match goes on each kind of page: the box after the tabs, the
// record at the end of the side column.
struct Spot {
    const char* topBar;
    const char* side;
    bool sections;  // the side is the inspector: folding sections, titled by the client
};
const Spot kSpots[] = {
    {"stepViewTopBar", "stepViewLeftColumn", true},
    {"briefTopBar", "briefColumn", false},
};

// The component `id` under `root` and its parent, or nullptrs.
std::pair<ui::Component*, ui::Component*> findWithParent(ui::Component* root, const std::string& id) {
    for (int i = 0; i < root->children_size(); ++i) {
        ui::Component* child = root->mutable_children(i);
        if (child->id() == id) return {child, root};
        const auto found = findWithParent(child, id);
        if (found.first != nullptr) return found;
    }
    return {nullptr, nullptr};
}

// Takes out every component `id` under `root`.
void removeAll(ui::Component* root, const std::string& id) {
    auto* children = root->mutable_children();
    for (int i = children->size() - 1; i >= 0; --i) {
        if (children->Get(i).id() == id) children->DeleteSubrange(i, 1);
        else removeAll(children->Mutable(i), id);
    }
}

// A match move is one claim, the player's own: the ordinary forms' "Add
// another claim" and "Said by" are left off (DuelHandler drops them).
void oneClaimForms(ui::Component* root) {
    for (auto& child : *root->mutable_children()) {
        const std::string& id = child.id();
        if (id == "claimSentenceInput" || id == "challengeSentenceInput") (*child.mutable_attributes())["maxInputs"] = "1";
        oneClaimForms(&child);
    }
}

void insertAfter(ui::Component* parent, const std::string& id, const ui::Component& c) {
    auto* children = parent->mutable_children();
    int at = children->size();
    for (int i = 0; i < children->size(); ++i) {
        if (children->Get(i).id() == id) at = i + 1;
    }
    *children->Add() = c;
    for (int i = children->size() - 1; i > at; --i) children->SwapElements(i, i - 1);
}

// A small round marker, as the Brief draws them.
ui::Component dot(const std::string& id, const std::string& color) {
    ui::Component d = box(id, {{"width", "8px"}, {"height", "8px"}, {"min-width", "8px"}, {"border-radius", "9999px"},
                               {"background", color}, {"flex", "0 0 auto"}, {"display", "block"}, {"gap", "0"}});
    return d;
}

// The match, for one viewer.
class Layer {
public:
    Layer(const moderator_to_vr::DuelPage& match, const debate::Collection& collection, const user::User& viewer)
        : match_(match), s_(match.state()), collection_(collection),
          info_(viewer.engagement().debating_info()),
          key_(std::to_string(match.debate_id()) + "_" + std::to_string(duel::Version(match.state()))) {
        me_ = viewer.user_id();
        mine_ = s_.phase() == DuelState::ACTIVE && s_.turn_user_id() > 0 && s_.turn_user_id() == me_;
        if (mine_) {
            problems_ = duel::Problems(s_, me_, &after_, &fresh_);
            owedNow_ = duel::Owed(after_, me_);
        }
        if (mine_ && info_.duel_pick_turn() == duel::Version(s_)) pickOption_ = info_.duel_pick();
    }

    // The box under the tabs.
    ui::Component matchBox() const {
        const bool active = s_.phase() == DuelState::ACTIVE;
        std::string edge = mine_ ? "var(--accent)" : "";
        if (s_.phase() == DuelState::OVER) {
            edge = s_.ending() == DuelState::DID_NOT_ANSWER ? "var(--warn)"
                   : s_.ending() == DuelState::MAIN_CLAIM_CONCEDED || s_.ending() == DuelState::DEBATE_CONCEDED
                       ? "var(--concede)" : "var(--accent)";
        }
        ui::Component c = card("duelBar", "", edge);
        // A strip above the page's regions, like the walkthrough's guide box:
        // capped, so the argument keeps most of the window, and scrolling
        // inside the cap.
        // Higher while the creator picks the settings: there is no argument yet.
        const bool picking = s_.phase() == DuelState::WAITING && me_ == s_.defender_id();
        css(&c, {{"width", "auto"}, {"margin", spacing::Pad(3, 3, 0, 3)}, {"max-height", picking ? "70vh" : "36vh"}, {"overflow-y", "auto"},
                 {"gap", spacing::Step(2)}, {"padding", spacing::Pad(3, 4)}});
        ComponentGenerator::addChild(&c, text("duelPlayers",
            "1v1 match \xC2\xB7 " + match_.defender_name() + " defends the main claim. " +
                (s_.attacker_id() > 0 ? match_.attacker_name() + " attacks it." : std::string("Nobody has joined to attack it yet.")),
            kMuted));
        if (s_.phase() == DuelState::WAITING) {
            waiting(&c);
        } else if (s_.phase() == DuelState::OVER) {
            over(&c);
        } else if (!mine_) {
            const bool player = duel::IsPlayer(s_, me_);
            ComponentGenerator::addChild(&c, text("duelNext", name(s_.turn_user_id()) + " is taking their turn.", kHeadline));
            ComponentGenerator::addChild(&c, text("duelClock",
                timeLeft() + (player ? ". You'll see their moves when they end their turn." : "."), kBody));
            if (player && !info_.duel_notice().empty()) {
                ComponentGenerator::addChild(&c, text("duelNotice", info_.duel_notice(), kWarn));
            }
        } else {
            turn(&c);
        }
        // The page asks again by itself only while it is somebody else's
        // turn, or while the defender waits for someone to accept, so
        // nothing the player is typing is ever redrawn under them.
        const bool awaitingOpponent = s_.phase() == DuelState::WAITING && me_ == s_.defender_id();
        if ((active && !mine_) || awaitingOpponent) {
            ui::Component marker = ComponentGenerator::createContainer("duelPending", "", "", "", "", "", "", "");
            css(&marker, {{"display", "none"}});
            ComponentGenerator::addChild(&c, marker);
        }
        return c;
    }

    bool hasRecord() const { return s_.turns_size() > 0; }
    bool showsRules() const { return s_.phase() != DuelState::OVER; }

    ui::Component record(bool caption) const {
        ui::Component list = card("duelHistory", caption ? "Turn by turn" : "");
        int shownTurn = -1;
        for (int i = 0; i < s_.turns_size(); ++i) {
            const DuelTurn& t = s_.turns(i);
            // Old matches: every move was a turn of its own.
            const int turn = t.turn_number() > 0 ? t.turn_number() : i + 1;
            if (turn != shownTurn) {
                shownTurn = turn;
                ComponentGenerator::addChild(&list, text("duelTurnHead" + std::to_string(i + 1),
                    "Turn " + std::to_string(turn) + " \xC2\xB7 " + name(t.actor_id()),
                    {{"color", "var(--text)"}, {"font-size", "13.5px"}, {"font-weight", "650"}, {"margin", spacing::Pad(2, 0, 0, 0)}}));
            }
            const std::string target = t.target_claim_id() == s_.main_claim_id() || t.target_claim_id() <= 0
                ? std::string("the main claim") : quoted(words(t.target_claim_id()));
            std::string line;
            switch (t.kind()) {
                case DuelTurn::CHALLENGE_CLAIM: line = "Challenged " + target + ": " + quoted(words(t.claim_id())); break;
                case DuelTurn::CHALLENGE_STEP: line = "Said " + target + " doesn't follow: " + quoted(words(t.claim_id())); break;
                case DuelTurn::SUPPORT: line = "Gave a reason for " + target + ": " + quoted(words(t.claim_id())); break;
                case DuelTurn::CONCEDE:
                    line = t.on_step() ? "Accepted that " + target + " doesn't follow." : "Conceded " + target + ".";
                    break;
                case DuelTurn::GIVE_UP: line = "Gave up: " + quoted(words(t.claim_id())); break;
                case DuelTurn::AGREE: line = "Agreed this is true: " + quoted(words(t.claim_id())); break;
                case DuelTurn::CONCEDE_DEBATE: line = "Conceded the debate."; break;
                case DuelTurn::TIMED_OUT: line = "Ran out of time. The turn passed, and nothing unsent was kept."; break;
                case DuelTurn::NO_MORE: line = "Had no further challenge."; break;
                case DuelTurn::PASS: line = "Ended the turn without a move."; break;
                default: line = "Ran out of time."; break;
            }
            ComponentGenerator::addChild(&list, text("duelTurn" + std::to_string(i + 1), line, kBody));
        }
        return list;
    }

    // How a turn works, as this match's settings have it.
    ui::Component rules(const std::string& id, bool caption) const {
        ui::Component c = card(id, caption ? "How a turn works" : "");
        const int64_t seconds = duel::TurnSeconds(s_);
        const int cap = duel::ChallengeCap(s_);
        const int limit = s_.settings().turn_limit();
        std::vector<std::string> lines = {
            "In your turn you can make several moves with the ordinary buttons on the debate: challenge your "
            "opponent's claims, say one doesn't follow, add reasons under your own claims, agree that one of "
            "theirs is true, give up one of your own, or concede a challenge against you.",
            "Nothing you do is sent until you end your turn. Until then your moves show dashed, and you can change "
            "them or take them out.",
            "Giving up a part doesn't end the match. Agreeing a challenge is true doesn't answer it: you can still "
            "say it doesn't follow.",
            duel::MustAnswer(s_)
                ? "You can't end your turn while a challenge against you is unanswered. Answer it by challenging it "
                  "back, saying it doesn't follow, or conceding it."
                : "You can end your turn with challenges against you unanswered. They stay marked as unanswered.",
            cap > 0 ? "You can make " + (cap == 1 ? std::string("1 new challenge") : std::to_string(cap) + " new challenges") +
                          " a turn. Answers to challenges against you don't count."
                    : "There is no limit on new challenges a turn.",
            seconds > 0
                ? "You have " + duel::TimeLeft(seconds) + " to end each turn. If time runs out, " +
                      (s_.settings().timeout_passes()
                           ? std::string("the turn passes to the other player and nothing unsent is kept.")
                           : std::string("the match ends with \xE2\x80\x9C" "didn't answer\xE2\x80\x9D and nothing unsent is kept."))
                : "There is no time limit on a turn.",
            std::string("The match ends when the defender concedes the main claim (at once, not at the end of the turn), "
                        "when either player concedes the debate, when the attacker has no further challenge") +
                (seconds > 0 && !s_.settings().timeout_passes() ? ", when someone runs out of time" : "") +
                (limit > 0 ? ", or after " + std::to_string(limit) + " turns" : "") +
                ". The page says how it ended, not who was right.",
        };
        int i = 0;
        for (const std::string& line : lines) {
            ComponentGenerator::addChild(&c, text(id + std::to_string(i++), line, kBody));
        }
        return c;
    }

    // ---- The page's own accounts of the argument, told as the match has it ----
    // The ordinary page works out who owes what, and what became of each
    // claim, from the statuses; a match has its own record (given up, agreed,
    // owed), so in a match these parts are retold from that. Ordinary
    // debates never come here.

    // "Who has not replied yet", on the Debate view (inspector) and the Brief.
    void retellWaiting(ui::Component* root) const {
        const duel::Board b = board();
        std::vector<std::pair<int, std::vector<int>>> owed;
        for (const int who : {me_, s_.defender_id(), s_.attacker_id()}) {
            if (who <= 0 || !duel::IsPlayer(s_, who)) continue;
            bool seen = false;
            for (const auto& o : owed) seen = seen || o.first == who;
            if (seen) continue;
            const std::vector<int> list = duel::Owed(b, who);
            if (!list.empty()) owed.push_back({who, list});
        }
        auto lines = [&](ui::Component* into, const std::string& prefix, bool withButtons) {
            for (const auto& [who, list] : owed) {
                const bool you = who == me_;
                const std::string count = std::to_string(list.size()) + (list.size() == 1 ? " reply waiting" : " replies waiting");
                ComponentGenerator::addChild(into, text(prefix + "Who_" + std::to_string(who),
                    (you ? "You" : name(who)) + ": " + count +
                        (you ? " for your answer (challenge it back, say it doesn't follow, or concede it)" : ""),
                    {{"color", "var(--open)"}, {"font-size", "14px"}, {"font-weight", "500"}, {"margin", spacing::Pad(1, 0, 0, 0)}}));
                for (const int c : list) {
                    ui::Component r = row(prefix + "Row_" + std::to_string(who) + "_" + std::to_string(c));
                    css(&r, {{"padding-left", spacing::Step(3)}});
                    ComponentGenerator::addChild(&r, text(prefix + "Item_" + std::to_string(who) + "_" + std::to_string(c),
                        "\xE2\x80\xA2 " + name(b.OwnerOf(c)) + ": " + words(c), kBody));
                    if (withButtons && you) ComponentGenerator::addChild(&r, claimLink("Answer it", c, "var(--accent)"));
                    ComponentGenerator::addChild(into, r);
                }
            }
        };
        if (ui::Component* panel = findWithParent(root, "debateStatusPanel").first) {
            panel->clear_children();
            if (owed.empty()) {
                ComponentGenerator::addChild(panel, text("debateStatusText", "Nobody. Every reply has an answer.", kBody));
            } else {
                lines(panel, "duelOwedPanel", false);
            }
        }
        const auto [card, parent] = findWithParent(root, "briefOwed");
        if (card != nullptr) {
            if (owed.empty()) {
                removeAll(parent, "briefOwed");
            } else {
                ui::Component caption = card->children_size() > 0 ? card->children(0) : ui::Component();
                card->clear_children();
                *card->add_children() = caption;
                lines(card, "duelOwedBrief", true);
            }
        }
    }

    // The Brief: each exchange's lines, and the last words at the top.
    void retellBrief(ui::Component* root) const {
        const duel::Board b = board();
        std::set<int> owed, gaveUp;
        for (const int who : {s_.defender_id(), s_.attacker_id()}) {
            if (who <= 0) continue;
            for (const int c : duel::Owed(b, who)) owed.insert(c);
        }
        for (const auto& t : s_.turns()) {
            if (t.kind() == DuelTurn::GIVE_UP) gaveUp.insert(t.claim_id());
        }
        if (mine_) {
            for (const auto& m : s_.draft()) {
                if (m.kind() == DuelTurn::GIVE_UP) gaveUp.insert(m.target_claim_id());
            }
        }
        // "Where the real argument is" counts replies to parts given up as
        // waiting; the exchanges and "Who has not replied yet" say it right.
        removeAll(root, "briefArgued");
        exchanges(root, b, owed, gaveUp);
        lastWords(root, b, owed);
    }

private:
    duel::Board board() const { return mine_ ? after_ : duel::Read(s_); }
    std::string who(int userId, bool capital) const {
        if (userId == me_ && me_ > 0) return capital ? "You" : "you";
        return name(userId);
    }

    void exchanges(ui::Component* root, const duel::Board& b, const std::set<int>& owed, const std::set<int>& gaveUp) const {
        const std::string movePrefix = "briefSiteMove_";
        std::vector<ui::Component*> sites;
        collect(root, "briefSiteMoves_", &sites);
        for (ui::Component* moves : sites) {
            const std::string sid = moves->id().substr(std::string("briefSiteMoves_").size());
            const std::string mine = movePrefix + sid + "_";
            std::vector<std::string> waitingOn;
            int firstOwed = 0;
            google::protobuf::RepeatedPtrField<ui::Component> lines;
            // "X gave this up" closes the thread it heads: it waits until the
            // replies under the claim given up have been listed.
            std::vector<std::pair<int, ui::Component>> closing;
            auto under = [&](int c, int top) {
                for (int x = c, guard = 0; x > 0 && guard < 1000; x = b.ParentOf(x), ++guard) {
                    if (x == top) return true;
                    if (x == b.main) break;
                }
                return false;
            };
            auto close = [&](int next) {
                for (auto it = closing.begin(); it != closing.end();) {
                    if (next > 0 && under(next, it->first)) { ++it; continue; }
                    *lines.Add() = it->second;
                    it = closing.erase(it);
                }
            };
            for (const ui::Component& line : moves->children()) {
                ui::Component kept = line;
                const int c = line.id().rfind(mine, 0) == 0 ? std::atoi(line.id().substr(mine.size()).c_str()) : 0;
                close(c);
                const auto kind = b.kind.find(c);
                if (kind != b.kind.end() && kind->second == DuelTurn::CHALLENGE_STEP) {
                    kept.set_text(who(b.OwnerOf(c), true) + " said it doesn't follow: " + words(c));
                }
                *lines.Add() = kept;
                if (c <= 0) continue;
                const std::string cid = std::to_string(c);
                const auto agreed = b.agreedBy.find(c);
                if (agreed != b.agreedBy.end()) {
                    for (const int by : agreed->second) {
                        *lines.Add() = text("duelSiteAgreed_" + sid + "_" + cid, who(by, true) + " agreed this is true.",
                                            {{"color", "var(--settled)"}, {"font-size", "13px"}, {"margin", "0"}});
                    }
                }
                if (gaveUp.count(c) > 0) {
                    closing.push_back({c, text("duelSiteGaveUp_" + sid + "_" + cid,
                        who(b.OwnerOf(c), true) + " gave up " + quoted(shortened(words(c))) + ".",
                        {{"color", "var(--text-3)"}, {"font-size", "13px"}, {"margin", "0"}})});
                }
                if (owed.count(c) > 0) {
                    if (firstOwed == 0) firstOwed = c;
                    const int answerer = b.OwnerOf(b.ParentOf(c));
                    waitingOn.push_back(who(answerer, false));
                    ui::Component r = box("duelSiteWaiting_" + sid + "_" + cid,
                        {{"display", "flex"}, {"flex-direction", "row"}, {"align-items", "center"}, {"gap", spacing::Step(2)}});
                    ComponentGenerator::addChild(&r, dot("duelSiteWaitingDot_" + sid + "_" + cid, "var(--open)"));
                    ComponentGenerator::addChild(&r, text("duelSiteWaitingText_" + sid + "_" + cid,
                        (answerer == me_ ? std::string("You have") : name(answerer) + " has") + " not replied to this yet.",
                        {{"color", "var(--open)"}, {"font-size", "13.5px"}, {"font-weight", "500"}, {"margin", "0"}}));
                    *lines.Add() = r;
                }
            }
            close(0);
            moves->mutable_children()->Swap(&lines);
            // "Open in debate" goes to what is waiting, if anything is.
            if (firstOwed > 0) {
                std::vector<ui::Component*> opens;
                if (ui::Component* buttons = findWithParent(root, "briefSiteButtons_" + sid).first) {
                    collect(buttons, "briefOpenClaim_", &opens);
                }
                for (ui::Component* open : opens) open->set_id("briefOpenClaim_" + std::to_string(firstOwed));
            }

            // The exchange's own last line: now only a summary of the above.
            ui::Component* status = findWithParent(root, "briefSiteStatus_" + sid).first;
            ui::Component* dotOf = findWithParent(root, "briefSiteDot_" + sid).first;
            if (status == nullptr) continue;
            std::string say, color;
            if (!waitingOn.empty()) {
                std::vector<std::string> names;
                for (const auto& n : waitingOn) {
                    if (std::find(names.begin(), names.end(), n) == names.end()) names.push_back(n);
                }
                std::string list;
                for (size_t i = 0; i < names.size(); ++i) list += (i ? " and " : "") + names[i];
                say = "Waiting on " + list + " (marked above).";
                color = "var(--open)";
            } else if (status->text().find("conceded") != std::string::npos) {
                continue;
            } else {
                say = "Nothing here is waiting for a reply.";
                color = "var(--settled)";
            }
            status->set_text(say);
            (*status->mutable_css())["color"] = color;
            if (dotOf != nullptr) (*dotOf->mutable_css())["background"] = color;
            // "Start here" points at an exchange that is waiting.
            if (waitingOn.empty()) {
                removeAll(root, "briefSiteHinge_" + sid);
                if (ui::Component* block = findWithParent(root, "briefSite_" + sid).first) {
                    (*block->mutable_css())["border-left"] = "1px solid var(--line)";
                }
            }
        }
    }

    // The top's last words: one left under a part given up says so plainly,
    // and goes in a group of its own.
    void lastWords(ui::Component* root, const duel::Board& b, const std::set<int>& owed) const {
        const auto [lead, column] = findWithParent(root, "briefVerdict");
        if (lead == nullptr) return;
        const std::string prefix = "briefLastWord_";
        ui::Component given = card("duelGivenUp", "Given up");
        google::protobuf::RepeatedPtrField<ui::Component> kept;
        for (const ui::Component& line : lead->children()) {
            const int c = line.id().rfind(prefix, 0) == 0 ? std::atoi(line.id().substr(prefix.size()).c_str()) : 0;
            const int p = c > 0 && b.owner.count(c) ? b.ParentOf(c) : 0;
            if (c <= 0 || p <= 0 || b.Alive(p) || owed.count(c) > 0) {
                *kept.Add() = line;
                continue;
            }
            const auto kind = b.kind.find(p);
            const bool challenge = kind != b.kind.end() && duel::IsChallenge(kind->second);
            ui::Component moved = line;
            moved.set_text("Last word: " + who(b.OwnerOf(c), false) + ", " + quoted(words(c)) + " " +
                           who(b.OwnerOf(p), true) + " gave up the " + (challenge ? "challenge" : "claim") + " it answers.");
            ComponentGenerator::addChild(&given, moved);
        }
        if (given.children_size() <= 1) return;
        lead->mutable_children()->Swap(&kept);
        insertAfter(column, "briefVerdict", given);
    }

    // Every component under `root` whose id starts with `prefix`.
    static void collect(ui::Component* root, const std::string& prefix, std::vector<ui::Component*>* out) {
        for (auto& child : *root->mutable_children()) {
            if (child.id().rfind(prefix, 0) == 0) out->push_back(&child);
            else collect(&child, prefix, out);
        }
    }

    const moderator_to_vr::DuelPage& match_;
    const DuelState& s_;
    const debate::Collection& collection_;
    const user_engagement::DebatingInfo& info_;
    const std::string key_;        // <debate>_<version>: which page a press is from
    int me_ = 0;
    bool mine_ = false;            // the viewer is taking their turn
    duel::Board after_;            // as it would be with the viewer's turn sent
    std::map<int, std::string> problems_;  // move -> what is wrong with it
    int fresh_ = 0;                // new challenges this turn
    std::vector<int> owedNow_;     // still owed, counting this turn
    std::string pickOption_;       // "stop": the confirm is open

    std::string words(int claimId) const {
        auto it = collection_.claims_by_id().find(claimId);
        return it == collection_.claims_by_id().end() ? std::string() : it->second.sentence();
    }
    std::string name(int userId) const {
        return userId == s_.defender_id() ? match_.defender_name() : match_.attacker_name();
    }
    int opponent() const { return duel::OpponentOf(s_, me_); }
    std::string timeLeft() const {
        if (s_.deadline() <= 0) return "No time limit";
        return duel::TimeLeft(s_.deadline() - match_.now()) + " left";
    }
    bool capFull() const { return duel::ChallengeCap(s_) > 0 && fresh_ >= duel::ChallengeCap(s_); }

    // A link that opens claim `claimId` on the Debate view, picked, from
    // either tab (the Brief's own "open this claim" press).
    ui::Component claimLink(const std::string& label, int claimId, const std::string& color) const {
        ui::Component link = ComponentGenerator::createButton("briefOpenClaim_" + std::to_string(claimId),
                                                              label, "", "", "", "", "", "", "");
        css(&link, {{"color", color}, {"font-size", "14px"}, {"font-weight", "500"},
                    {"text-decoration", "underline"}, {"background", "transparent"}, {"border", "none"},
                    {"padding", "0"}, {"text-align", "left"}, {"white-space", "normal"}, {"cursor", "pointer"},
                    {"align-self", "flex-start"}});
        return link;
    }

    void waiting(ui::Component* c) const {
        if (me_ == s_.defender_id()) {
            ComponentGenerator::addChild(c, text("duelInviteCaption", "Invite your opponent", kCaption));
            ComponentGenerator::addChild(c, text("duelInviteHow",
                "Send this link to the person you want to debate. The first person to accept it plays against you.", kBody));
            ui::Component link = text("duelInviteLink", "", {{"margin", "0"}});
            // The page knows its own address; the server only the path.
            ComponentGenerator::addAttribute(&link, "data-copy-path",
                "/debate/" + std::to_string(match_.debate_id()) + "?join=" + s_.invite_code());
            ComponentGenerator::addChild(c, link);
            ComponentGenerator::addChild(c, text("duelInviteClock",
                "No clock is running yet. It starts when they accept.", kMuted));
            settingsForm(c);
        } else if (match_.invited()) {
            ComponentGenerator::addChild(c, text("duelAcceptCaption", "You're invited", kCaption));
            ComponentGenerator::addChild(c, text("duelAcceptHow",
                match_.defender_name() + " wants you to attack this claim. These are the rules; they can't change "
                "once you accept.", kBody));
            settingsList(c);
            ComponentGenerator::addChild(c, button("duelJoin_" + std::to_string(match_.debate_id()),
                                                   "Accept and play", true));
        } else {
            ComponentGenerator::addChild(c, text("duelClosedHow",
                "Waiting for an opponent. Only someone with " + match_.defender_name() + "'s invite link can join.", kBody));
            settingsList(c);
        }
        if (!info_.duel_notice().empty()) ComponentGenerator::addChild(c, text("duelNotice", info_.duel_notice(), kWarn));
    }

    // The settings, chosen by the match's creator while nobody has accepted.
    struct Setting {
        const char* id;
        const char* label;
        const std::vector<duel::Choice>* choices;
        int64_t value;
    };
    std::vector<Setting> settings() const {
        const debate::DuelSettings& x = s_.settings();
        return {
            {"duelSetTime", "Time per turn", &duel::TimeChoices(), x.turn_seconds()},
            {"duelSetTimeout", "When time runs out", &duel::TimeoutChoices(), x.timeout_passes() ? 1 : 0},
            {"duelSetAnswers", "Must every challenge be answered before ending a turn?", &duel::AnswerChoices(),
             x.answers_optional() ? 1 : 0},
            {"duelSetCap", "New challenges a turn", &duel::CapChoices(), x.challenges_per_turn()},
            {"duelSetLimit", "Turn limit (then it ends with no winner named)", &duel::LimitChoices(), x.turn_limit()},
            {"duelSetFirst", "Who takes the first turn", &duel::FirstChoices(), x.defender_first() ? 1 : 0},
        };
    }
    void settingsForm(ui::Component* c) const {
        ComponentGenerator::addChild(c, text("duelSettingsCaption", "How the match is played", kCaption));
        ui::Component grid = box("duelSettings", {{"display", "flex"}, {"flex-wrap", "wrap"}, {"gap", spacing::Pad(2, 4)}});
        for (const Setting& x : settings()) {
            ui::Component field = box(std::string(x.id) + "Field", {{"display", "flex"}, {"flex-direction", "column"}, {"width", "auto"},
                                                                    {"gap", spacing::Step(1)}, {"min-width", "200px"},
                                                                    {"flex", "1 1 200px"}});
            ComponentGenerator::addChild(&field, text(std::string(x.id) + "Label", x.label, kMuted));
            std::vector<std::string> options;
            for (const auto& choice : *x.choices) options.push_back(choice.words);
            ComponentGenerator::addChild(&field, ComponentGenerator::createDropdown(
                x.id, options, duel::ChoiceWords(*x.choices, x.value), x.id, "bg-gray-800", "text-white",
                "border-gray-600", "p-2", "rounded", "w-full"));
            ComponentGenerator::addChild(&grid, field);
        }
        ComponentGenerator::addChild(c, grid);
        ComponentGenerator::addChild(c, small("duelSettings_" + std::to_string(match_.debate_id()), "Save settings"));
        ComponentGenerator::addChild(c, text("duelSettingsNote",
            "Your opponent sees these before they accept. They're fixed once someone does.", kMuted));
    }
    void settingsList(ui::Component* c) const {
        ui::Component list = box("duelSettingsList", {{"display", "flex"}, {"flex-direction", "column"}, {"gap", "2px"}});
        for (const Setting& x : settings()) {
            ComponentGenerator::addChild(&list, text(std::string(x.id) + "Shown",
                std::string(x.label) + ": " + duel::ChoiceWords(*x.choices, x.value), kBody));
        }
        ComponentGenerator::addChild(c, list);
    }

    void over(ui::Component* c) const {
        const bool late = s_.ending() == DuelState::DID_NOT_ANSWER;
        ComponentGenerator::addChild(c, text("duelResultCaption", "Match over", kCaption));
        ComponentGenerator::addChild(c, text("duelResultLine", duel::EndingLine(s_, name(s_.ended_by())), kHeadline));
        std::string more;
        if (late) {
            more = "Their turn ran out. That isn't a concession, and it doesn't show the claim is true or false.";
        } else if (s_.ending() == DuelState::NO_FURTHER_CHALLENGE || s_.ending() == DuelState::DEBATE_CONCEDED) {
            more = "The main claim wasn't conceded. That doesn't prove it.";
        } else if (s_.ending() == DuelState::TURN_LIMIT) {
            more = "No winner is named. Here is what was still unanswered on each side.";
        } else {
            more = "That is how the match ended. The page doesn't judge who was right.";
        }
        ComponentGenerator::addChild(c, text("duelResultMore", more, kBody));
        if (s_.ending() != DuelState::TURN_LIMIT) return;
        const duel::Board board = duel::Read(s_);
        for (const int who : {s_.defender_id(), s_.attacker_id()}) {
            const std::vector<int> owed = duel::Owed(board, who);
            const std::string id = who == s_.defender_id() ? "duelLeftDefender" : "duelLeftAttacker";
            ui::Component list = box(id, {{"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"},
                                          {"gap", spacing::Pad(1, 4)}, {"align-items", "baseline"}});
            ComponentGenerator::addChild(&list, text(id + "Caption",
                name(who) + (owed.empty() ? " had answered everything." : " had not answered:"), kCaption));
            for (const int x : owed) ComponentGenerator::addChild(&list, claimLink(quoted(shortened(words(x))), x, "var(--challenge)"));
            ComponentGenerator::addChild(c, list);
        }
    }

    std::string nextStep() const {
        const int owed = static_cast<int>(owedNow_.size());
        if (owed > 0 && duel::MustAnswer(s_)) {
            return "Your turn. Answer " + plural(owed, "challenge", "challenges") + ", then end your turn.";
        }
        if (owed > 0) {
            return "Your turn. " + plural(owed, "challenge is", "challenges are") +
                   " waiting for your answer. You can also end your turn without answering.";
        }
        if (s_.draft_size() > 0) {
            return "Your turn. " + plural(s_.draft_size(), "move is", "moves are") +
                   " ready. End your turn to send them to " + name(opponent()) + ".";
        }
        if (me_ == s_.attacker_id()) {
            return "Your turn. Challenge any of " + name(s_.defender_id()) +
                   "'s claims, or say you have no further challenge.";
        }
        return "Your turn. Nothing is waiting for your answer. Add a reason if you like, then end your turn.";
    }

    // The player taking their turn: what to do, what is owed, what they have
    // done so far, and End turn.
    void turn(ui::Component* c) const {
        ComponentGenerator::addChild(c, text("duelNext", nextStep(), kHeadline));
        ComponentGenerator::addChild(c, text("duelClock",
            (s_.deadline() > 0 ? timeLeft() + " to end your turn. " : std::string("No time limit on this turn. ")) +
                name(opponent()) + " sees nothing you do until you end it.", kBody));

        if (pickOption_.empty() && !info_.duel_notice().empty()) {
            ComponentGenerator::addChild(c, text("duelNotice", info_.duel_notice(), kWarn));
        }

        if (!owedNow_.empty()) {
            ui::Component list = box("duelOwed", {{"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"},
                                                  {"gap", spacing::Pad(1, 4)}, {"align-items", "baseline"}});
            ComponentGenerator::addChild(&list, text("duelOwedCaption",
                duel::MustAnswer(s_) ? "Still to answer:" : "Not answered yet:", kCaption));
            for (const int owed : owedNow_) {
                ComponentGenerator::addChild(&list, claimLink(quoted(shortened(words(owed))), owed, "var(--challenge)"));
            }
            ComponentGenerator::addChild(c, list);
        }
        if (s_.draft_size() > 0) ComponentGenerator::addChild(c, moveList());

        if (fresh_ > 0) {
            const int cap = duel::ChallengeCap(s_);
            ComponentGenerator::addChild(c, text("duelCap",
                "New challenges this turn: " + std::to_string(fresh_) + (cap > 0 ? " of " + std::to_string(cap) : std::string()) + "." +
                    (capFull() ? " Answers to challenges against you still don't count." : ""),
                kMuted));
        }
    }

public:
    // The turn panel: fixed in the corner while the player takes their turn,
    // so End turn is always to hand. It says what stands in End turn's way,
    // and has Concede debate, quieter, behind a confirm.
    bool hasPanel() const { return mine_; }
    ui::Component panel() const {
        ui::Component p = ComponentGenerator::createContainer("duelDock", "", "", "", "", "", "", "");
        const int unsent = s_.draft_size();
        const int owed = static_cast<int>(owedNow_.size());
        std::string count = unsent == 0 ? std::string("No moves yet") : plural(unsent, "move", "moves") + " not sent";
        if (owed > 0) count += " \xC2\xB7 " + plural(owed, "challenge", "challenges") + " to answer";
        ComponentGenerator::addChild(&p, text("duelDockCount", count, kLabel));

        if (pickOption_ == "stop") {
            ComponentGenerator::addChild(&p, text("duelStopWhat",
                "This ends the match. It will say that " + name(me_) +
                    " has no further challenge. That can't be undone.", kBody));
            confirm(&p, "duelStop_" + key_, "End the match");
            return p;
        }
        const std::string inTheWay = duel::EndTurnProblem(s_, me_, match_.now());
        const bool attackerIdle = me_ == s_.attacker_id() && unsent == 0 && (owed == 0 || !duel::MustAnswer(s_));
        if (!inTheWay.empty() && !attackerIdle) {
            ComponentGenerator::addChild(&p, text("duelBlocked", "You can't end your turn yet. " + inTheWay, kWarn));
        }
        ui::Component actions = row("duelActions");
        if (attackerIdle) {
            ComponentGenerator::addChild(&actions, button("duelPick_stop_0_" + key_, "I have no further challenge", true));
        } else {
            ui::Component end = button("duelEnd_" + key_,
                unsent > 0 ? "End turn and send " + plural(unsent, "move", "moves") : "End turn", true);
            if (!inTheWay.empty()) ComponentGenerator::addAttribute(&end, "data-disabled", inTheWay);
            ComponentGenerator::addChild(&actions, end);
        }
        ui::Component concede = small("duelConcede_" + key_, "Concede debate");
        css(&concede, {{"background", "transparent"}, {"color", "var(--text-3)"}});
        ComponentGenerator::addAttribute(&concede, "data-confirm-title", "Concede the debate?");
        ComponentGenerator::addAttribute(&concede, "data-confirm-text",
            "You give up the whole debate. " + name(opponent()) + " wins. This can't be undone.");
        ComponentGenerator::addAttribute(&concede, "data-confirm-yes", "Concede the debate");
        ComponentGenerator::addChild(&actions, concede);
        ComponentGenerator::addChild(&p, actions);
        return p;
    }

private:

    std::string describe(const debate::DuelDraftMove& m) const {
        const std::string on = quoted(words(m.target_claim_id()));
        switch (m.kind()) {
            case DuelTurn::CHALLENGE_CLAIM: return "Challenge to " + on;
            case DuelTurn::CHALLENGE_STEP: return "Says this doesn't follow: " + on;
            case DuelTurn::SUPPORT: return "Reason for " + on;
            case DuelTurn::CONCEDE: return "Concede " + on;
            case DuelTurn::GIVE_UP: return "Give up: " + on;
            case DuelTurn::AGREE: return "Agree this is true: " + on;
            default: return "";
        }
    }

    // This turn's moves, as a list: each one shown on the debate, or taken out.
    ui::Component moveList() const {
        ui::Component list = box("duelMoves", {{"display", "flex"}, {"flex-direction", "column"}, {"gap", spacing::Step(1)}});
        ComponentGenerator::addChild(&list, text("duelMovesCaption", "Your moves this turn (not sent yet)", kCaption));
        for (const auto& m : s_.draft()) {
            const std::string id = "duelMove" + std::to_string(m.id());
            ui::Component item = row(id);
            std::string line = describe(m);
            if (duel::Writes(m.kind())) line += ": " + quoted(words(m.claim_id()).empty() ? m.claim() : words(m.claim_id()));
            ComponentGenerator::addChild(&item, text(id + "What", line, kBody));
            ComponentGenerator::addChild(&item, claimLink("Show", duel::Writes(m.kind()) ? m.claim_id() : m.target_claim_id(),
                                                          "var(--accent)"));
            ui::Component out = claimLink("Take out", 0, "var(--text-3)");
            out.set_id("duelRemove_" + std::to_string(m.id()) + "_" + key_);
            ComponentGenerator::addChild(&item, out);
            const auto problem = problems_.find(m.id());
            if (problem != problems_.end()) ComponentGenerator::addChild(&item, text(id + "Problem", problem->second, kWarn));
            ComponentGenerator::addChild(&list, item);
        }
        return list;
    }

    void confirm(ui::Component* parent, const std::string& id, const std::string& label) const {
        ui::Component r = row(id + "Row");
        ComponentGenerator::addChild(&r, button(id, label, true));
        ComponentGenerator::addChild(&r, button("duelPick_back_0_" + key_, "Go back", false));
        ComponentGenerator::addChild(parent, r);
    }

};

}  // namespace

void DuelView::MarkMatch(const moderator_to_vr::DuelPage& match, const user::User& viewer,
                         rendering_info::FullDebateViewInfo* info) {
    const DuelState& s = match.state();
    const bool mine = s.phase() == DuelState::ACTIVE && s.turn_user_id() > 0 && s.turn_user_id() == viewer.user_id();
    info->set_in_match(true);
    info->set_match_locked(!mine);
    if (mine) {
        for (const int id : duel::DraftClaims(s)) info->add_pending_claim_ids(id);
    }
    duel::Board board;
    if (mine) duel::Problems(s, viewer.user_id(), &board);
    else board = duel::Read(s);
    // Given up, or hanging from something given up: nothing more to do there.
    for (const auto& entry : board.owner) {
        if (entry.first > 0 && !board.Alive(entry.first)) info->add_match_given_ids(entry.first);
    }
    for (const auto& [claim, who] : board.agreedBy) {
        if (who.count(viewer.user_id()) > 0) info->add_match_agreed_ids(claim);
    }
}

void DuelView::AddMatchLayer(ui::Page* page, const moderator_to_vr::DuelPage& match,
                             const debate::Collection& collection, const user::User& viewer) {
    if (page->components_size() == 0) return;
    ui::Component* root = page->mutable_components(0);
    // The model doesn't take part in a match (DebateModerator refuses it).
    removeAll(root, "chatColumn");
    for (const char* id : {"claimVoiceLabel", "claimVoiceInput", "challengeVoiceLabel", "challengeVoiceInput"}) {
        removeAll(root, id);
    }
    oneClaimForms(root);
    // The Brief's "Start here" speaks of camps and sources; a match is two
    // people, and its box says where to start.
    removeAll(root, "briefStartHere");
    const Layer layer(match, collection, viewer);
    layer.retellWaiting(root);
    layer.retellBrief(root);
    if (layer.hasPanel()) ComponentGenerator::addChild(root, layer.panel());
    for (const Spot& spot : kSpots) {
        const auto [bar, barParent] = findWithParent(root, spot.topBar);
        if (bar == nullptr) continue;
        insertAfter(barParent, spot.topBar, layer.matchBox());
        ui::Component* side = findWithParent(root, spot.side).first;
        if (side == nullptr) return;
        if (layer.hasRecord()) {
            ui::Component record = layer.record(!spot.sections);
            if (spot.sections) ComponentGenerator::addAttribute(&record, "data-section", "Turn by turn");
            ComponentGenerator::addChild(side, record);
        }
        if (layer.showsRules()) {
            ui::Component rules = layer.rules("duelRules", !spot.sections);
            if (spot.sections) {
                ComponentGenerator::addAttribute(&rules, "data-section", "How a turn works");
                ComponentGenerator::addAttribute(&rules, "data-section-start", "closed");
            }
            ComponentGenerator::addChild(side, rules);
        }
        return;
    }
}
