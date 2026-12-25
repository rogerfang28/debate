#pragma once

// Where the record runs one way, and where it is still argued.
//
// A part is a subdebate, or any claim with a reply against it, read with
// everything under it (a subdebate further down is a part of its own, so the
// walk stops there). Every reply against something is either answered (a
// reply against it) or not. A part's record is ONE-SIDED when
//   (a) every reply nobody has answered is on the same side, so no line ends
//       with the other side's reply waiting, and
//   (b) at least one thing a reader can lean on beyond who spoke last:
//       - Conceded: the holder of the losing claim gave it up;
//       - Agreed across sides: a voice from the losing claim's own camp holds
//         something on the answering side (restates it, or makes it);
//       - Checkable: a claim on the answering side that still stands quotes
//         a figure from a peer-reviewed paper or a major assessment.
// With (a) and no (b) one side merely has the last word. With replies waiting
// on both sides it is contested. A subdebate nobody challenged whose claim
// both camps hold is "agreed by both sides" (CommonGround.h's rule).
//
// None of this is a verdict and none of it touches the status engine: it
// describes the record. Unanswered is never a loss; only a concession is.
// Camps and source kinds are as the case states them (Claim.voice_camp,
// Source.kind), never guessed. What was searched for a missing reply is the
// record's own sentence, from the description of the last reply.
//
// The Brief, the focus view and the map all read this one function, so they
// cannot disagree.

#include "BasisRegistry.h"
#include "Branch.h"
#include "ClaimVoice.h"
#include "collection.pb.h"
#include "rendering_info.pb.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace onesided {

struct Concession {
    int relationId = 0;
    int concederId = 0;
};

inline std::vector<Concession> ConcessionsOf(const rendering_info::FullDebateViewInfo& info) {
    std::vector<Concession> out;
    for (int i = 0; i < info.conceded_relation_ids_size() && i < info.conceder_ids_size(); ++i) {
        out.push_back({info.conceded_relation_ids(i), info.conceder_ids(i)});
    }
    return out;
}

// "Soon & Baliunas", "Neukom et al.", "CERES team": more than one person.
inline bool Plural(const std::string& names) {
    return names.find(',') != std::string::npos || names.find(" & ") != std::string::npos ||
           names.find(" and ") != std::string::npos || names.find("et al") != std::string::npos ||
           names.find(" team") != std::string::npos;
}

enum class State {
    OneSided,      // (a) and (b)
    LastWordOnly,  // (a) without (b)
    Contested,     // replies waiting on both sides
};

// Strongest first.
enum class Signal {
    Conceded = 0,
    Agreed = 1,     // across sides: see above
    Checkable = 2,
    None = 3,
};

struct Part {
    int claimId = 0;
    bool subdebate = false;
    State state = State::Contested;
    // The side every waiting reply is on: against the part's claim, or for it.
    bool againstTop = true;
    Signal signal = Signal::None;
    bool conceded = false;
    bool agreed = false;     // agreed across sides
    bool bothCamps = false;  // the part's own claim is held by both camps, never challenged
    bool checkable = false;
    // The reply that does the work: the one on the answering side, still
    // standing, aimed most directly at the part's claim (at the claim
    // itself before its reasons, then the shallowest). For a claim both
    // camps hold, the other camp's restatement.
    int decidingId = 0;
    // The reply nobody has answered at the end of the deciding line; the
    // deciding reply itself when nobody answered it.
    int lastId = 0;
    int agreedId = 0;    // the claim the losing side's own camp holds
    int checkableId = 0; // the claim quoting the figure
    std::string holder;    // whose the part's claim is
    std::string replier;   // who made the deciding reply
    std::string answered;  // whose claim it answers
    std::string waitingOn; // whose claim the last reply answers
    // ...and they answered a reason given for that reply, not the reply itself.
    bool repliedBelow = false;
    std::string lastBy;    // who made the last reply
    std::string agreedBy;
    std::string agreedCamp;  // "skeptic", "mainstream"
    // How the agreeing voice holds it: restating someone's claim (AGREES),
    // replying in turn, or giving a reason; and whose claim that is.
    enum class How { Restates, Replies, Reason } agreedHow = How::Restates;
    std::string agreedWith;
    std::string checkableBy;
    std::string checkableKind;  // "paper", "assessment"
    std::string searched;  // the record's sentence about looking for a reply
    int waitingFor = 0;     // replies nobody answered, on the part claim's side
    int waitingAgainst = 0; // and against it
    std::string concededBy;

    // Most settled first: by signal, then with two signals before one, then
    // the fewest replies waiting.
    int rank() const {
        int r = static_cast<int>(signal) * 10;
        if (signal != Signal::Conceded && agreed && checkable) r -= 5;
        return r;
    }

    // A short line for the map: a fact about the record, never who is right.
    std::string label() const {
        switch (state) {
            case State::Contested: return "Argued on both sides";
            case State::LastWordOnly: return "Last word to one side, nothing checkable";
            default: break;
        }
        if (conceded) return "Conceded by " + (concededBy.empty() ? std::string("its holder") : concededBy);
        if (bothCamps) return "Agreed by both sides";
        if (agreed) return "Answer agreed by both sides";
        return "Answered with checkable figures";
    }

    // The few words that fit on a map card after "Start here".
    std::string shortLabel() const {
        if (state != State::OneSided) return label();
        if (conceded) return "conceded";
        if (bothCamps) return "both sides agree";
        if (agreed) return "answer agreed";
        return "checkable";
    }

    // The second line: who has not replied.
    std::string waitingLine() const {
        if (state != State::OneSided || conceded || bothCamps || waitingOn.empty()) return "";
        return waitingOn + (Plural(waitingOn) ? " have" : " has") + " not replied" + (repliedBelow ? " directly" : "") +
               (lastId == decidingId ? "" : " to the last answer");
    }
};

namespace detail {

inline std::string lower(std::string s) {
    for (char& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

// A number in the source's own words that is more than a year: "6.4",
// "130 times", "46%", "7", but not "1998" on its own.
inline bool HasFigure(const std::string& words) {
    size_t i = 0;
    while (i < words.size()) {
        if (!std::isdigit(static_cast<unsigned char>(words[i]))) { ++i; continue; }
        size_t j = i;
        while (j < words.size() && (std::isdigit(static_cast<unsigned char>(words[j])) ||
                                    ((words[j] == '.' || words[j] == ',') && j + 1 < words.size() &&
                                     std::isdigit(static_cast<unsigned char>(words[j + 1]))))) {
            ++j;
        }
        const std::string token = words.substr(i, j - i);
        // A number glued to letters before it is a name, not a figure: CO2, S20, AR6, CMIP6.
        if (i > 0 && std::isalpha(static_cast<unsigned char>(words[i - 1]))) { i = j; continue; }
        const bool plainYear = token.size() == 4 && token.find_first_not_of("0123456789") == std::string::npos &&
                               (token.rfind("1", 0) == 0 || token.rfind("20", 0) == 0);
        // "1998-2005" or "1990s" are dates too.
        const bool decade = plainYear && j < words.size() && words[j] == 's';
        if (!plainYear && !decade) return true;
        i = j;
    }
    return false;
}

// Whether a sentence about a missing reply is about `who`: it names nobody
// else after "from" or "by" ("No reply from Lockwood or Frohlich" is not
// about Svensmark; "No skeptic reply" and "No reply from the Connolly group"
// can be).
inline bool AboutWho(const std::string& sentence, const std::string& who) {
    for (const std::string& word : {std::string(" from "), std::string(" by ")}) {
        size_t at = 0;
        while ((at = sentence.find(word, at)) != std::string::npos) {
            size_t start = at + word.size();
            size_t end = start;
            while (end < sentence.size() && (std::isalpha(static_cast<unsigned char>(sentence[end])) ||
                                             static_cast<unsigned char>(sentence[end]) >= 0x80)) {
                ++end;
            }
            const std::string name = sentence.substr(start, end - start);
            if (!name.empty() && std::isupper(static_cast<unsigned char>(name[0])) &&
                who.find(name) == std::string::npos) {
                return false;
            }
            at = end;
        }
    }
    return true;
}

// The record's own sentence about looking for a reply from `who`: "No reply
// from Clark to this point was found; searched: ...". Empty when it has none.
inline std::string SearchedSentence(const std::string& description, const std::string& who) {
    const std::string low = lower(description);
    size_t at = 0;
    while ((at = low.find("no ", at)) != std::string::npos) {
        const bool wordStart = at == 0 || !std::isalpha(static_cast<unsigned char>(low[at - 1]));
        const size_t stop = low.find(". ", at);
        const size_t end = stop == std::string::npos ? low.size() : stop + 1;
        const std::string sentence = low.substr(at, end - at);
        if (wordStart && sentence.find("repl") != std::string::npos &&
            (sentence.find("found") != std::string::npos || sentence.find("searched") != std::string::npos) &&
            AboutWho(description.substr(at, end - at), who)) {
            std::string out = description.substr(at, end - at);
            while (!out.empty() && std::isspace(static_cast<unsigned char>(out.back()))) out.pop_back();
            return out;
        }
        at += 3;
    }
    return "";
}

// Whether a part's written conclusion may be shown. It reports the record, so
// it never names a winner: no debunk, wrong, myth, win, won, false, true,
// right, whole words or their stems. "Agreed" and "settled" are allowed only
// where the record has a concession or agreement across sides for the part
// (pass the part, or null when there is none). The heading "They agree:" is
// not "agreed" and is always allowed.
inline bool ConclusionAllowed(const std::string& text, const Part* part) {
    const bool onRecord = part && (part->conceded || part->agreed || part->bothCamps);
    size_t i = 0;
    while (i < text.size()) {
        if (!std::isalpha(static_cast<unsigned char>(text[i]))) { ++i; continue; }
        size_t j = i;
        while (j < text.size() && std::isalpha(static_cast<unsigned char>(text[j]))) ++j;
        const std::string w = lower(text.substr(i, j - i));
        i = j;
        for (const char* stem : {"debunk", "wrong", "myth"}) {
            if (w.rfind(stem, 0) == 0) return false;
        }
        for (const char* word : {"win", "wins", "won", "winner", "winners", "false", "true", "right"}) {
            if (w == word) return false;
        }
        if ((w == "agreed" || w == "settled") && !onRecord) return false;
    }
    return true;
}

}  // namespace detail

// The parts' names as a reader sees them (display names). FindParts works
// in usernames, which claim statuses are stored under; this is for after,
// just before the parts are written out. A field naming no account (a list,
// a label) comes back as it was.
inline void ShowNames(std::map<int, Part>& parts, const std::function<std::string(const std::string&)>& shown) {
    for (auto& entry : parts) {
        Part& p = entry.second;
        for (std::string* name : {&p.holder, &p.replier, &p.answered, &p.waitingOn, &p.lastBy, &p.agreedBy,
                                  &p.agreedWith, &p.checkableBy, &p.concededBy}) {
            *name = shown(*name);
        }
    }
}

// Every part of the debate, by its claim.
inline std::map<int, Part> FindParts(const debate::Collection& c, const std::vector<Concession>& concessions,
                                     const std::function<std::string(int)>& nameOf) {
    const branch::Tree tree = branch::TreeOf(c);
    auto claimOf = [&](int id) -> const debate::Claim* {
        auto it = c.claims_by_id().find(id);
        return it == c.claims_by_id().end() ? nullptr : &it->second;
    };
    auto voiceOf = [&](int id) {
        const debate::Claim* claim = claimOf(id);
        return claim ? nameOf(ClaimVoiceId(*claim)) : std::string();
    };
    auto campOf = [&](int id) {
        const debate::Claim* claim = claimOf(id);
        return claim ? claim->voice_camp() : std::string();
    };
    auto kindOf = [&](int id) {
        const debate::Claim* claim = claimOf(id);
        return claim && claim->sources_size() > 0 ? claim->sources(0).kind() : std::string();
    };
    auto excerptOf = [&](int id) {
        const debate::Claim* claim = claimOf(id);
        return claim && claim->sources_size() > 0 ? claim->sources(0).excerpt() : std::string();
    };
    auto isReply = [](const branch::Step& s) { return s.against && !bases::Groups(s.basis); };

    // Concessions: the claim given up, and by whom.
    std::map<int, int> relationTarget;
    for (const auto& [target, steps] : tree.under) {
        for (const branch::Step& s : steps) relationTarget[s.relationId] = target;
    }
    std::map<int, int> concederOf;      // claim -> who gave it up
    std::map<int, int> concededTo;      // claim -> the reply it was given up to
    for (const Concession& k : concessions) {
        auto t = relationTarget.find(k.relationId);
        if (t == relationTarget.end()) continue;
        concederOf.emplace(t->second, k.concederId);
        for (const branch::Step& s : tree.under.at(t->second)) {
            if (s.relationId == k.relationId) concededTo.emplace(t->second, s.claimId);
        }
    }

    // What has become of each claim, as OutcomeWalk counts it: untouched,
    // defended (every reply to it answered), challenged, conceded.
    enum class Outcome { Untouched, Defended, Challenged, Conceded };
    std::map<int, Outcome> outcomes;
    std::function<Outcome(int)> outcomeOf = [&](int id) -> Outcome {
        auto known = outcomes.find(id);
        if (known != outcomes.end()) return known->second;
        outcomes[id] = Outcome::Untouched;  // a loop stops here
        Outcome out = Outcome::Untouched;
        auto under = tree.under.find(id);
        if (under != tree.under.end()) {
            for (const branch::Step& s : under->second) {
                if (!isReply(s)) continue;
                if (out == Outcome::Untouched) out = Outcome::Defended;
                const Outcome o = outcomeOf(s.claimId);
                if (o == Outcome::Untouched || o == Outcome::Defended) out = Outcome::Challenged;
            }
        }
        if (concederOf.count(id)) out = Outcome::Conceded;
        outcomes[id] = out;
        return out;
    };
    auto stands = [&](int id) {
        const Outcome o = outcomeOf(id);
        return o == Outcome::Untouched || o == Outcome::Defended;
    };

    // Which claims are parts.
    std::set<int> subdebates, parts;
    for (const auto& [above, steps] : tree.under) {
        for (const branch::Step& s : steps) {
            if (bases::Groups(s.basis)) subdebates.insert(s.claimId);
            else if (isReply(s)) parts.insert(above);
        }
    }
    parts.insert(subdebates.begin(), subdebates.end());
    // A group (a claim with subdebates under it) is not itself argued.
    for (auto it = parts.begin(); it != parts.end();) {
        bool group = false;
        auto under = tree.under.find(*it);
        if (under != tree.under.end()) {
            for (const branch::Step& s : under->second) group = group || bases::Groups(s.basis);
        }
        it = group ? parts.erase(it) : std::next(it);
    }

    std::map<int, Part> out;
    for (int top : parts) {
        Part part;
        part.claimId = top;
        part.subdebate = subdebates.count(top) > 0;
        part.holder = voiceOf(top);

        // The walk: each claim's side (true = the part's claim's side), how
        // deep it is, and the claim it hangs from.
        struct Seen {
            bool side;
            int depth;
            int parent;
            bool reply;
            bool restates;
        };
        std::map<int, Seen> seen{{top, {true, 0, 0, false, false}}};
        std::vector<int> order{top};
        for (size_t i = 0; i < order.size(); ++i) {
            const int id = order[i];
            auto under = tree.under.find(id);
            if (under == tree.under.end()) continue;
            for (const branch::Step& s : under->second) {
                if (bases::Groups(s.basis) || seen.count(s.claimId)) continue;
                const Seen& from = seen.at(id);
                seen[s.claimId] = {s.against ? !from.side : from.side, from.depth + 1, id, isReply(s),
                                   bases::Restates(s.basis)};
                order.push_back(s.claimId);
            }
        }

        // A claim and everything under it, within the part.
        auto lineOf = [&](int from) {
            std::set<int> line{from};
            std::vector<int> todo{from};
            while (!todo.empty()) {
                const int id = todo.back();
                todo.pop_back();
                auto under = tree.under.find(id);
                if (under == tree.under.end()) continue;
                for (const branch::Step& st : under->second) {
                    if (!seen.count(st.claimId) || !line.insert(st.claimId).second) continue;
                    todo.push_back(st.claimId);
                }
            }
            return line;
        };

        bool anyReply = false;
        for (int id : order) {
            const Seen& s = seen.at(id);
            if (!s.reply) continue;
            anyReply = true;
            if (outcomeOf(id) != Outcome::Untouched) continue;
            (s.side ? part.waitingFor : part.waitingAgainst)++;
        }

        // The other camp's restatement of an unchallenged claim, both camps
        // holding it (CommonGround.h).
        if (!anyReply) {
            if (!part.subdebate) continue;
            const std::string camp = campOf(top);
            if (camp != "mainstream" && camp != "skeptic") continue;
            for (int id : order) {
                const Seen& s = seen.at(id);
                if (s.parent != top || !s.restates || !s.side) continue;
                const std::string other = campOf(id);
                if ((other == "mainstream" || other == "skeptic") && other != camp) {
                    part.state = State::OneSided;
                    part.againstTop = false;
                    part.bothCamps = true;
                    part.agreed = true;
                    part.signal = Signal::Agreed;
                    part.decidingId = part.lastId = part.agreedId = id;
                    part.replier = part.agreedBy = voiceOf(id);
                    part.agreedCamp = other;
                    part.agreedHow = Part::How::Restates;
                    part.agreedWith = part.holder;
                    break;
                }
            }
            if (part.bothCamps) out.emplace(top, part);
            continue;
        }

        if (concederOf.count(top)) {
            part.state = State::OneSided;
            part.againstTop = true;
            part.conceded = true;
            part.signal = Signal::Conceded;
            part.concededBy = nameOf(concederOf.at(top));
            part.decidingId = part.lastId = concededTo.count(top) ? concededTo.at(top) : 0;
            part.replier = voiceOf(part.decidingId);
            out.emplace(top, part);
            continue;
        }
        if (part.waitingFor > 0 && part.waitingAgainst > 0) {
            part.state = State::Contested;
            out.emplace(top, part);
            continue;
        }
        if (part.waitingFor == 0 && part.waitingAgainst == 0) {
            // Every reply conceded to or otherwise closed: nothing waiting.
            part.state = State::Contested;
            out.emplace(top, part);
            continue;
        }
        part.againstTop = part.waitingAgainst > 0;
        const bool winning = !part.againstTop;  // the answering side, as a side of `top`

        // A reply by the answering side directly at a losing-side claim that
        // gave way to it: conceded.
        for (int id : order) {
            const Seen& s = seen.at(id);
            if (!s.reply || s.side != winning) continue;
            if (concederOf.count(s.parent) && concededTo.count(s.parent) && concededTo.at(s.parent) == id) {
                part.conceded = true;
                part.concededBy = nameOf(concederOf.at(s.parent));
                part.decidingId = part.lastId = id;
                break;
            }
        }

        // The deciding reply: on the answering side, standing, aimed most
        // directly at the part's claim.
        if (part.decidingId == 0) {
            // Equally direct: one quoting a checkable figure itself first,
            // then the earliest.
            auto ownFigure = [&](int id) {
                const std::string kind = kindOf(id);
                return (kind == "paper" || kind == "assessment") && detail::HasFigure(excerptOf(id));
            };
            int best = 0;
            for (int id : order) {
                const Seen& s = seen.at(id);
                if (!s.reply || s.side != winning || !stands(id)) continue;
                if (best == 0) { best = id; continue; }
                const Seen& b = seen.at(best);
                if (s.depth != b.depth) {
                    if (s.depth < b.depth) best = id;
                    continue;
                }
                if (ownFigure(id) != ownFigure(best)) {
                    if (ownFigure(id)) best = id;
                    continue;
                }
                if (id < best) best = id;
            }
            part.decidingId = best;
            // The shallowest reply nobody answered under it, on its side.
            int last = 0;
            if (best > 0) {
                const std::set<int> inLine = lineOf(best);
                for (int id : order) {
                    if (!inLine.count(id)) continue;
                    const Seen& s = seen.at(id);
                    if (!s.reply || s.side != winning || outcomeOf(id) != Outcome::Untouched) continue;
                    if (last == 0 || s.depth < seen.at(last).depth) last = id;
                }
            }
            part.lastId = last > 0 ? last : best;
        }
        if (part.decidingId == 0) {
            part.state = State::LastWordOnly;
            out.emplace(top, part);
            continue;
        }
        part.replier = voiceOf(part.decidingId);
        part.lastBy = voiceOf(part.lastId);
        const std::set<int> line = lineOf(part.decidingId);
        // Nearest the deciding reply first: itself, then its line, then the
        // shallowest elsewhere.
        auto nearer = [&](int a, int b) {
            auto place = [&](int id) { return id == part.decidingId ? 0 : line.count(id) ? 1 : 2; };
            if (place(a) != place(b)) return place(a) < place(b);
            return seen.at(a).depth < seen.at(b).depth;
        };
        const int answeredByLast = seen.at(part.lastId).parent;
        part.waitingOn = voiceOf(answeredByLast);
        part.repliedBelow = !part.waitingOn.empty() &&
            branch::AnsweredFurtherDown(tree, part.lastId, [&](int id) { return voiceOf(id) == part.waitingOn; });
        const debate::Claim* last = claimOf(part.lastId);
        // Said where the last reply is, or where the claim it answers is.
        if (last) part.searched = detail::SearchedSentence(last->description(), part.waitingOn);
        const debate::Claim* answered = claimOf(answeredByLast);
        if (part.searched.empty() && answered) part.searched = detail::SearchedSentence(answered->description(), part.waitingOn);

        // Agreed across sides: the losing side's own camp holds something on
        // the answering side that still stands.
        // Only across camps: a dispute inside one camp has no other side's
        // voice to agree.
        const std::string losingCamp = campOf(seen.at(part.decidingId).parent);
        part.answered = voiceOf(seen.at(part.decidingId).parent);
        if ((losingCamp == "mainstream" || losingCamp == "skeptic") && campOf(part.decidingId) != losingCamp) {
            // In their own words: a restatement (AGREES) or a reply of their
            // own. A source quoted as a reason doesn't hold the conclusion
            // it is used for.
            int bestAgreed = 0;
            for (int id : order) {
                const Seen& s = seen.at(id);
                if (s.side != winning || id == top || !stands(id) || campOf(id) != losingCamp) continue;
                if (!s.restates && !s.reply) continue;
                if (bestAgreed == 0 || nearer(id, bestAgreed)) bestAgreed = id;
            }
            if (bestAgreed > 0) {
                part.agreed = true;
                part.agreedId = bestAgreed;
                part.agreedBy = voiceOf(bestAgreed);
                part.agreedCamp = losingCamp;
                const Seen& a = seen.at(bestAgreed);
                part.agreedHow = a.restates ? Part::How::Restates : a.reply ? Part::How::Replies : Part::How::Reason;
                part.agreedWith = voiceOf(a.parent);
            }
        }
        // Checkable: a standing claim on the answering side quoting a figure
        // from a paper or an assessment. The deciding reply's own first.
        {
            int bestFigure = 0;
            for (int id : order) {
                const Seen& s = seen.at(id);
                if (s.side != winning || id == top || !stands(id)) continue;
                const std::string kind = kindOf(id);
                if ((kind != "paper" && kind != "assessment") || !detail::HasFigure(excerptOf(id))) continue;
                if (bestFigure == 0 || nearer(id, bestFigure)) bestFigure = id;
            }
            if (bestFigure > 0) {
                part.checkable = true;
                part.checkableId = bestFigure;
                part.checkableBy = voiceOf(bestFigure);
                part.checkableKind = kindOf(bestFigure);
            }
        }
        part.signal = part.conceded ? Signal::Conceded
                    : part.agreed   ? Signal::Agreed
                    : part.checkable ? Signal::Checkable
                                     : Signal::None;
        part.state = part.signal == Signal::None ? State::LastWordOnly : State::OneSided;
        out.emplace(top, part);
    }
    return out;
}

// Whether `inner` sits under `outer` in the debate.
inline bool Inside(const branch::Tree& tree, int inner, int outer) {
    std::set<int> seen{inner};
    for (auto it = tree.parentOf.find(inner); it != tree.parentOf.end(); it = tree.parentOf.find(it->second)) {
        if (it->second == outer) return true;
        if (!seen.insert(it->second).second) break;
    }
    return false;
}

// What a reader is pointed to. "Start here": one-sided parts, most settled
// first, leaving out one inside another that is listed. "Where the real
// argument is": the rest that are argued (contested, or one side with the
// last word and nothing more), likewise only the outermost. `within` keeps
// only parts under (or at) that claim; 0 for the whole debate.
struct Lists {
    std::vector<const Part*> startHere;
    std::vector<const Part*> argued;
};
inline Lists ListsOf(const std::map<int, Part>& parts, const branch::Tree& tree, int within = 0) {
    Lists lists;
    auto inScope = [&](int id) { return within == 0 || id == within || Inside(tree, id, within); };
    std::vector<const Part*> one, rest;
    for (const auto& [id, p] : parts) {
        if (!inScope(id)) continue;
        (p.state == State::OneSided ? one : rest).push_back(&p);
    }
    auto outermost = [&](std::vector<const Part*>& list) {
        std::vector<const Part*> kept;
        for (const Part* p : list) {
            bool nested = false;
            for (const Part* q : list) nested = nested || (q != p && Inside(tree, p->claimId, q->claimId));
            if (!nested) kept.push_back(p);
        }
        list = kept;
    };
    outermost(one);
    // A contested part inside a one-sided one is the one-sided part's detail.
    std::vector<const Part*> argued;
    for (const Part* p : rest) {
        bool underOne = false;
        for (const Part* q : one) underOne = underOne || Inside(tree, p->claimId, q->claimId);
        if (!underOne) argued.push_back(p);
    }
    outermost(argued);
    std::stable_sort(one.begin(), one.end(), [](const Part* a, const Part* b) {
        if (a->rank() != b->rank()) return a->rank() < b->rank();
        if (a->subdebate != b->subdebate) return a->subdebate;
        return a->waitingAgainst + a->waitingFor < b->waitingAgainst + b->waitingFor;
    });
    std::stable_sort(argued.begin(), argued.end(), [](const Part* a, const Part* b) {
        if ((a->state == State::Contested) != (b->state == State::Contested)) return a->state == State::Contested;
        if (a->subdebate != b->subdebate) return a->subdebate;
        return a->waitingAgainst + a->waitingFor > b->waitingAgainst + b->waitingFor;
    });
    lists.startHere = one;
    lists.argued = argued;
    return lists;
}

// The Brief's sentence for a one-sided part: what happened, what a reader
// can lean on, and who has not replied, with what the record says was
// searched. Facts about the record only.
inline std::string Reason(const Part& p) {
    auto camp = [](const std::string& c, bool many) {
        if (c == "skeptic") return std::string(many ? "skeptics" : "a skeptic");
        return std::string(many ? "mainstream voices" : "a mainstream voice");
    };
    auto has = [](const std::string& who) { return who + (Plural(who) ? " have" : " has"); };
    if (p.state == State::Contested) {
        return "Replies are waiting on both sides: " + std::to_string(p.waitingAgainst) +
               (p.waitingAgainst == 1 ? " against " : " against ") + (p.holder.empty() ? "the claim" : p.holder + "\xE2\x80\x99s claim") +
               " and " + std::to_string(p.waitingFor) + " for it have no answer yet.";
    }
    if (p.state == State::LastWordOnly) {
        return std::string("Every line ends with a reply ") + (p.againstTop ? "against " : "for ") +
               (p.holder.empty() ? "the claim" : p.holder + "\xE2\x80\x99s claim") +
               ", but nothing here is agreed across sides or rests on published figures, so it is the last word and no more.";
    }
    if (p.conceded) {
        return (p.concededBy.empty() ? std::string("Its holder") : p.concededBy) + " conceded to " +
               (p.replier.empty() ? std::string("the reply") : p.replier) + ".";
    }
    if (p.bothCamps) {
        return "Nobody has challenged it, and " + p.agreedBy + ", " + camp(p.agreedCamp, Plural(p.agreedBy)) +
               (Plural(p.agreedBy) ? ", say" : ", says") + " the same as " + (p.holder.empty() ? std::string("its holder") : p.holder) + ".";
    }
    const std::string whose = p.holder.empty() ? std::string("the claim") : p.holder + "\xE2\x80\x99s claim";
    std::string out = p.againstTop ? "Every line here ends with a reply against " + whose + ". "
                                   : "Every challenge to " + whose + " has been answered. ";
    out += p.replier + " answered " + (p.answered.empty() ? std::string("it") : p.answered) + ".";
    if (p.agreed) {
        const bool many = Plural(p.agreedBy);
        out += " " + p.agreedBy + ", " + camp(p.agreedCamp, many) + " like " +
               (p.answered.empty() ? std::string("the other side") : p.answered) + ", ";
        if (p.agreedHow == Part::How::Restates) {
            out += (many ? "say" : "says") + std::string(" the same as ") + p.agreedWith + ".";
        } else {
            out += (many ? "are" : "is") + std::string(" on the answering side too, replying to ") + p.agreedWith + ".";
        }
    }
    if (p.checkable) {
        out += std::string(" It rests on figures from ") +
               (p.checkableKind == "assessment" ? "a major assessment" : "a peer-reviewed paper") +
               (p.checkableBy.empty() ? "" : " (" + p.checkableBy + ")") + ".";
    }
    if (!p.waitingOn.empty()) {
        const std::string directly = p.repliedBelow ? " directly" : "";
        out += p.lastId == p.decidingId
                   ? " " + has(p.waitingOn) + " not replied" + directly + "."
                   : " The exchange went on, and " + has(p.waitingOn) + " not replied" + directly + " to " + p.lastBy + "\xE2\x80\x99s last answer.";
        out += p.searched.empty() ? " No search for a reply is recorded." : " The record says: " + p.searched;
    }
    return out;
}

// For the map. Ids are strings, as the map keys claims.
inline std::string Json(const std::map<int, Part>& parts, const Lists& lists) {
    auto esc = [](const std::string& s) {
        std::string o;
        for (char ch : s) {
            if (ch == '"' || ch == '\\') o += '\\';
            if (ch == '\n') { o += "\\n"; continue; }
            o += ch;
        }
        return o;
    };
    std::set<int> listed, argued;
    for (const Part* p : lists.startHere) listed.insert(p->claimId);
    for (const Part* p : lists.argued) argued.insert(p->claimId);
    std::string out = "{";
    bool first = true;
    for (const auto& [id, p] : parts) {
        if (!listed.count(id) && !argued.count(id)) continue;
        out += std::string(first ? "" : ",") + "\"" + std::to_string(id) + "\":{\"state\":\"" +
               (p.state == State::OneSided ? "one" : p.state == State::Contested ? "contested" : "last") +
               "\",\"label\":\"" + esc(p.label()) + "\",\"short\":\"" + esc(p.shortLabel()) +
               "\",\"waiting\":\"" + esc(p.waitingLine()) +
               "\",\"deciding\":\"" + (listed.count(id) && p.decidingId > 0 ? std::to_string(p.decidingId) : std::string()) +
               "\"}";
        first = false;
    }
    return out + "}";
}

}  // namespace onesided
