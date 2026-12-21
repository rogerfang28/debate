# Emits test/scenarios/GravesSkill.pbtxt: does Graves (Deadlock) take less skill to
# play than Yamato? Built 2026-11-26 at the user's request. Voices are players on
# Valve's official Deadlock forum, a hero-guide site and a stats site; every excerpt
# is exact and was checked against its page. Win rates are live numbers, so each note
# says the date they were read. Both sides in their strongest real form; no verdict.
import io
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "GravesSkill.pbtxt")

N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

N.append(("root", "root", None, "antoniorib65",
  "Graves takes no skill or effort to play: her gun aims itself and does the work for you.",
  "", "https://forums.playdeadlock.com/threads/graves-needs-a-rework-atp.168758/",
  "Overall, thanks to her well designed kit graves players need no skill or effort",
  "The question: does Graves, a Deadlock hero added in January 2026, take less skill to play than heroes like Yamato? "
  "This is a player on Valve's official Deadlock forum, 3 October 2026, writing sarcastically about her kit."))

# ---- Her self-aiming gun ----------------------------------------------------------
C("g_aim_misfires", "root", "mmaguire135",
  "Her self-aiming gun often shoots the wrong target, so it doesn't play the game for you.",
  "EVIDENTIAL", "https://forums.playdeadlock.com/threads/graves-rework-idea-or-miss-please-park-your-tank.190942/",
  "the aim on her gun is the worst and almost always prioritizes the wrong target (hitting troopers farther back instead of confirming a soul for example)",
  "A Graves player on the official Deadlock forum, 21 November 2026. 'Confirming a soul' means collecting the money "
  "a defeated minion drops. No reply defending the self-aiming gun was found.")

# ---- Her flying skulls --------------------------------------------------------------
S("g_skulls_braindead", "root", "Amazigh",
  "Her jar of flying skulls is a big reason she's a 'braindead' easy hero to play and win with.",
  "NORMATIVE", "https://forums.playdeadlock.com/threads/graves-jar-of-dead-rework-concept-lichs-command.192388/",
  "one of the big reasons she is a braindead easy character to play and succeed at.",
  "A player on the official Deadlock forum, 26 November 2026, opening a thread on how to rework that ability.")
C("g_skulls_countered", "g_skulls_braindead", "UbiquityFancy",
  "The skulls only beat players who can't time their melee hits; against those who can, Graves struggles to get value from them.",
  "INFERENTIAL", "https://forums.playdeadlock.com/threads/graves-rework-ideas-i-thought-of-at-work.186239/",
  "they are very annoying to deal with for people who don't have the melee timing to deal with them properly, which of course also means that it's very annoying for Graves to get value with them when people do",
  "A Graves player on the official Deadlock forum, 6 November 2026, answering the same complaint before this thread. "
  "The same post grants that removing her self-aiming gun would give 'a good deal more skill expression'.")

# ---- Ratings and win rates ------------------------------------------------------------
S("g_coach_rating", "root", "Deadlock Coach",
  "A hero-guide site rates Yamato 'Difficult' to play but Graves only 'Medium'.",
  "AUTHORITY", "https://deadlock.coach/en/heroes/yamato",
  "Difficult",
  "The guide site deadlock.coach, read 26 November 2026: its Yamato page says 'Difficult', and its Graves page "
  "(deadlock.coach/en/heroes/graves) says 'Medium'.")
S("g_mb_graves", "root", "MetaBot",
  "Graves wins most often at low ranks and less at high ranks, which players usually read as the sign of an easy hero.",
  "EVIDENTIAL", "https://metabot.gg/en/deadlock/hero/graves",
  "Graves wins 55.6% at Low Skill and 51.8% at High Skill.",
  "The stats site metabot.gg, read 26 November 2026; these numbers change daily. She still wins more than half her "
  "games at every rank.")
C("g_mb_yamato", "g_mb_graves", "MetaBot",
  "Yamato's win rate also drops at high ranks, by about as much, so a drop at high ranks doesn't single out Graves as easy.",
  "EVIDENTIAL", "https://metabot.gg/en/deadlock/hero/yamato",
  "Yamato wins 49.2% at Medium Skill and 45.8% at High Skill.",
  "The same site, same day. Graves wins about 8 points more often than Yamato at the lowest ranks but under 2 points "
  "more at the top, so the gap does shrink as players get better; the top-rank figures rest on under 200 games.")
CAMP = {"antoniorib65": "graves-easy", "Amazigh": "graves-easy", "mmaguire135": "graves-skill",
        "UbiquityFancy": "graves-skill", "Deadlock Coach": "neutral", "MetaBot": "neutral"}

# ---- Emit ----------------------------------------------------------------------
def esc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')

lines = []
def step(*fields):
    lines.append("steps {\n  action {\n    username: \"guest\"")
    for k, v in fields:
        if isinstance(v, int):
            lines.append(f"    {k}: {v}")
        elif v:
            lines.append(f"    {k}: \"{esc(v)}\"")
    lines.append("  }\n}")

root = N[0]
lines.append('name: "GravesSkill"\n')
lines.append(f"# {root[4]}")
lines.append("# Generated by generators/gen_graves.py; edit the data there.\n")
step(("event_type", "CREATE_USER"))
step(("event_type", "CREATE_DEBATE"), ("debate_topic", root[4]), ("voice", root[3]),
     ("source_url", root[6]), ("source_excerpt", root[7]))
step(("event_type", "JOIN_DEBATE"), ("debate_id", 1))
step(("event_type", "ENTER_DEBATE"), ("debate_id", 1))
step(("event_type", "GO_TO_CLAIM"), ("claim_id", 1))
step(("event_type", "SUBMIT_EDIT_CLAIM_DESCRIPTION"), ("claim_description", root[8]))
step(("event_type", "SET_VOICE_CAMP"), ("claim_id", 1), ("voice_camp", CAMP[root[3]]))
ids = {"root": 1}
next_id = 2
excerpts = [n[7] for n in N]
assert len(excerpts) == len(set(excerpts))
for key, kind, anchor, voice, text, basis, url, excerpt, desc in N[1:]:
    assert anchor in ids, ("parent first", key)
    step(("event_type", "GO_TO_CLAIM"), ("claim_id", ids[anchor]))
    if kind == "support":
        step(("event_type", "ADD_CHILD_CLAIM"), ("claim_text", text), ("claim_description", desc),
             ("voice", voice), ("basis", basis), ("source_url", url), ("source_excerpt", excerpt))
    else:
        step(("event_type", "START_CHALLENGE_CLAIM"))
        step(("event_type", "ADD_CLAIM_TO_BE_CHALLENGED"), ("claim_id", ids[anchor]))
        step(("event_type", "OPEN_ADD_CHALLENGE"))
        step(("event_type", "SUBMIT_CHALLENGE_CLAIM"), ("claim_text", text), ("challenge_description", desc),
             ("voice", voice), ("basis", basis), ("source_url", url), ("source_excerpt", excerpt))
    ids[key] = next_id
    step(("event_type", "SET_VOICE_CAMP"), ("claim_id", next_id), ("voice_camp", CAMP[voice]))
    next_id += 1
lines.append("steps {")
lines.append(f'  expectations {{ check_type: "COLLECTION_SIZE" expected_count: {next_id - 1} }}')
lines.append("}")
io.open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
print(f"wrote {OUT}: {next_id - 1} claims")
