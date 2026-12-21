#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "collection.pb.h"

// The Brief: a debate reduced to what someone catching up needs.
//
// Two halves, kept apart on purpose.
//
// The STRUCTURE -- who holds the main claim true or false, which challenges
// exist, which are still unanswered and by whom, which one the whole case
// hangs on, what nobody disputes -- is computed here from the collection.
// It costs nothing, never lies, and is rebuilt on every page.
//
// The WORDS -- a one-sentence verdict, a three-sentence story, a short name
// for each battle site -- come from the model, which is given the structure
// and asked to write only those. It cannot add a site or get whose-turn
// wrong, because it is never asked for them.
namespace DebateBrief {

// One line of an exchange: a claim, and whose it is.
struct Move {
    int claimId = 0;
    std::string who;
    std::string text;
    // The claim is offered AGAINST something in this site.
    bool challenge = false;
    // The challenge answers an earlier challenge, rather than attacking the
    // site's own claim.
    bool reply = false;
    // The challenge is aimed at the reasoning for a claim, not the claim.
    bool againstReasoning = false;
};

// One battle site: a claim somebody challenged, and everything that
// followed. The first move is the claim; then each challenge to it, each
// followed by its replies, in the order they were made. Two people who
// challenge the same claim are at the same site.
struct Site {
    // The challenged claim's id -- stable, and what the words are filed
    // under.
    int id = 0;
    int targetClaimId = 0;
    std::vector<Move> moves;
    // Someone still owes a reply.
    bool open = false;
    // Who, when open: everyone at this site who still owes a reply.
    // Comma-joined for display.
    std::string turn;
    // When not open: how it closed ("Answered", "Paul conceded").
    std::string outcome;
    // What the reader is told: the people whose claim a last reply in this
    // site is aimed at and who have not answered it. Comma-joined. Narrower
    // than `turn`, which also names every holder of a claim that someone else
    // defended for them.
    std::string waitingOn;
    // Each of them answered a reason given for the reply instead (LastWord::repliedBelow).
    bool repliedBelow = false;
    // How far the challenged claim is from the main claim. 0 = the main
    // claim itself.
    int depth = 0;
    // The open site nearest the main claim: what the conclusion hangs on.
    bool hinge = false;
};

struct Stance {
    std::string who;
    debate::ClaimStatus status = debate::UNDETERMINED;
};

// One debate under a group: its top claim, and who owes a reply anywhere in it.
struct Subdebate {
    int claimId = 0;
    std::string who;
    std::string text;
    // Comma-joined; empty when nobody owes anything.
    std::string turn;
    // Linked to the topic by a challenge rather than a support.
    bool against = false;
    // As Site::waitingOn and repliedBelow, over every site in it.
    std::string waitingOn;
    bool repliedBelow = false;
};

// The end of one line of an exchange: a challenge or reply that nobody has
// replied to, and where it leaves the claim it answers. What the top of the
// Brief reads out, one line per exchange.
struct LastWord {
    enum class State {
        Waiting,   // the claim's own voice has not answered it
        Conceded,  // they gave the claim up to it
        Rejected,  // they marked it false
        Withdrew,  // they stopped holding the claim without conceding
        Unowned,   // nobody else's claim is at stake (no voice, or their own)
    };
    int siteId = 0;
    int claimId = 0;
    std::string who;
    std::string text;
    int answersClaimId = 0;
    // The voice of the claim it answers.
    std::string answers;
    State state = State::Unowned;
    // Waiting, but the same voice answered a reason given for this reply, further
    // down: they have not replied DIRECTLY (branch::AnsweredFurtherDown).
    bool repliedBelow = false;
    int depth = 0;
};

struct Facts {
    int rootClaimId = 0;
    std::string rootText;
    // The main claim's own description, e.g. where it sits among related debates.
    std::string rootDescription;
    // Empty when the root is a group: a title nobody claims.
    std::string rootHolder;
    // Set when the root is a group. It then has no stances and no hinge, and
    // isn't on the timeline: there is nothing to be for or against.
    bool rootIsGroup = false;
    std::vector<Subdebate> subdebates;
    // Everyone with a view on the main claim: true first, then false, then
    // undecided.
    std::vector<Stance> stances;
    // Hinge first, then the other open sites nearest the root first, then
    // the answered ones.
    std::vector<Site> sites;
    // Claims nobody challenged that more than one person holds true.
    std::vector<Move> commonGround;
    // Every claim in the order it was made.
    std::vector<Move> timeline;
    std::vector<std::string> sources;
    // Holder -> the challenge claims they have not answered. Same rule as
    // the Debate tab's open-challenges panel.
    std::map<std::string, std::vector<int>> openByHolder;
    // Every exchange's last word: waiting first, nearest the main claim first.
    std::vector<LastWord> lastWords;
};

// Display name for a user id (the voice of a claim, or its entrant).
using NameOf = std::function<std::string(int)>;

// `rootId`, when set, is taken as the main claim; otherwise it is found.
Facts Compute(const debate::Collection& collection, const NameOf& nameOf, int rootId = 0);

// Who a reader is told has not replied, by name: the voice of each claim that
// an unanswered last reply answers (LastWord Waiting), each with the replies
// waiting on them. The viewer's own list also keeps every challenge waiting on
// them as a holder (openByHolder), since those are theirs to answer. The Brief
// and the Debate tab's panel both show this.
std::map<std::string, std::vector<int>> WaitingOn(const Facts& facts, const std::string& viewer);

// What a reply in that list says after its words: where the answer sits when
// `who` gave one further down, else nothing.
std::string WaitingNote(const Facts& facts, const std::string& who, int claimId);

// The structure as text: what the model is shown, and what the fingerprint
// is taken over. Deterministic for a given debate.
std::string FactsText(const Facts& facts);
std::string Fingerprint(const Facts& facts);

// The full prompt for the model: rules, the structure, the JSON it must
// return.
std::string Prompt(const Facts& facts, const std::string& topic);

// What the model wrote.
struct Prose {
    std::string verdict;
    std::string story;
    // Site id -> its name.
    std::map<int, std::string> siteNames;
};

// Reads the model's reply. A ``` fence around the JSON is tolerated.
// Returns false with a reason when the reply is not usable.
bool ParseProse(const std::string& reply, Prose* prose, std::string* error);

// Storage form, for BRIEFS and the user record.
std::string SerializeProse(const Prose& prose);
bool DeserializeProse(const std::string& json, Prose* prose);

}  // namespace DebateBrief
