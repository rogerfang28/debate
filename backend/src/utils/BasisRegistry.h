#pragma once

#include "basis.pb.h"

#include <chrono>
#include <string>
#include <vector>

// The one place the code learns what kinds of reason exist.
//
// Reads backend/config/bases.pbtxt (or DEBATE_BASES_FILE) and answers the
// four questions the rest of the code used to answer from string literals:
// what the names are, which is the default, how each one propagates, and how
// to describe them to a model. Nothing outside this file should spell a basis
// name.
//
// The file is re-read when it changes -- checked by modification time and
// size, at most once a second -- so an edit shows up within a second without
// a restart, and drawing a page that asks about every link neither parses nor
// even looks at the file each time.
namespace bases {

// Where the registry is read from: DEBATE_BASES_FILE if set, else the first
// of a few locations relative to the executable that exists. The candidates
// differ because the server and the test binaries sit at different depths
// from backend/config.
std::string FilePath();

// The parsed registry. Empty -- and logged, once per file state -- if the
// file is missing or does not parse. An empty registry is survivable: the
// dropdowns show nothing, the prompts say so, writes carry no basis, and
// propagation falls back to COLLAPSE, which is what every link did before the
// registry existed.
const basis::BasisRegistry& Registry();

// The kinds of reason, in file order. This is the dropdown. The grouping kind
// isn't a reason, so it is left out; see GroupName.
std::vector<std::string> Names();

// The kind that makes a claim a subdebate of the one above it, else "".
std::string GroupName();

// Whether a link of this kind is a grouping link.
bool Groups(const std::string& name);

// Whether a link of this kind restates the claim above in another voice's own
// words, so that voice holds it too. See CommonGround.h.
bool Restates(const std::string& name);

// The entry marked is_default, else the first entry, else "".
std::string DefaultName();

bool IsKnown(const std::string& name);

// `name` if the registry knows it, otherwise "" with a warning. The write
// path runs every basis through this, so a stored basis is always one the
// registry can explain. Empty in, empty out, silently: unspecified is
// allowed and is not the same as unknown.
std::string Sanitize(const std::string& name);

// How a link of this kind carries status. Unknown, empty, and the two
// placeholder strings written before bases existed all get COLLAPSE, because
// that is the behaviour those links have always had.
basis::Propagation PropagationFor(const std::string& name);

// The registry explained to a model, one basis per line:
//   NAME -- description. Supporting: ... Challenging: ...
// Empty registry -> a line saying no kinds are configured, so a prompt never
// silently omits the section.
std::string GuideAsList();

// The same, as a single sentence fragment for a prompt that lists the
// options inline: NAME (as_challenge), NAME (as_challenge), ...
// Uses the challenge gloss because the one caller that wants this shape is
// asking the model to challenge.
std::string GuideInline();

// Drops the cached parse so the next access re-reads. Tests use it after
// pointing DEBATE_BASES_FILE somewhere else; production never needs it.
void ResetCache();

// How long one look at the file is trusted; a second by default. Tests that
// rewrite the file and expect the change at once set it to zero.
void SetRecheckInterval(std::chrono::milliseconds interval);

} // namespace bases
