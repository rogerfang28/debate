# Shared by the generators that write a Conclusion box (debate.Claim.conclusion):
# the same guard as OneSided.h detail::ConclusionAllowed, plus the house style the
# planning brief asked for (Dec 2026): plain words, at most three short lines, the
# last naming how the part ends.
#
# Each box ends in one of three ways, named in its last line:
#   "It comes down to (on the record): ..."   a concession, agreement from the
#        arguer's own camp, or an independent published check of the exact point
#   "It comes down to (a missing measurement): ..."   a named wall, stated by a source
#   "It comes down to (a question of what to count): ..."   each yardstick's answer is
#        given and accepted; what is left is which one to lead with
#   "It comes down to (a values question): ..."   a real should-question
# Hand-written; nothing here is computed from the record.
import re

ENDINGS = ("It comes down to (on the record):", "It comes down to (a missing measurement):",
           "It comes down to (a question of what to count):", "It comes down to (a values question):")
HEADINGS = ("They agree:", "They still disagree:", "Not challenged:", "What it says:") + ENDINGS
NEVER = {"win", "wins", "won", "winner", "winners", "false", "true", "right"}


def check(key, text, on_record=False):
    """Raise if `text` breaks the guard or the style. `on_record`: the part is
    conceded or held by both camps (OneSided.h), so "agreed"/"settled" may appear."""
    assert "_" not in text, (key, "a key in reader-facing text")
    lines = text.split("\n")
    assert 1 <= len(lines) <= 3, (key, "one to three lines")
    for line in lines:
        assert line.startswith(HEADINGS), (key, "unknown heading", line[:40])
        assert len(line) <= 330, (key, "a line too long for a twelve-year-old", len(line))
    assert lines[-1].startswith(ENDINGS), (key, "the last line names how it ends")
    for w in re.findall(r"[A-Za-z]+", text.lower()):
        assert not w.startswith(("debunk", "wrong", "myth")), (key, w)
        assert w not in NEVER, (key, w)
        assert w not in {"agreed", "settled"} or on_record, (key, w)


def kind_of(text):
    """'on the record', 'a missing measurement', 'a question of what to count' or 'a values question'."""
    last = text.split("\n")[-1]
    return last[len("It comes down to ("):last.index("):")]
