# Emits test/scenarios/Past1000Showcase.pbtxt: the climate swung between warm and
# cold centuries over the past thousand years, so today's warming may be partly a
# natural recovery. A short case for newcomers, built 2026-11-25.
#
# Source rule for this debate (the user's): every claim comes from a peer-reviewed
# research paper or a major scientific assessment; the one exception is the
# journal publisher's own formal statement about the paper at the top. No blogs,
# columns, TV, popular books or think-tank reports. Plain words in every summary
# and note; the quoted excerpts are exact and were checked against their pages.
#
# Kept out by the source rule: CO2 Science pages, the NIPCC reports, Singer &
# Avery's book, Soon's 2003 Senate testimony, the Harvard press release, blog
# replies, and the 2003 Eos exchange (Mann et al.; Soon, Baliunas & Legates).
# Left out for length: the 2022-2023 statistics exchange between Richardson &
# Benestad and Connolly et al., which the Sun debate covers in full.
import io
import os
import os as _os, sys as _sys
_sys.path.insert(0, _os.path.dirname(_os.path.abspath(__file__)))
from source_kinds import kind as source_kind  # debate.Source.kind, stated per address

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "Past1000Showcase.pbtxt")
SB = "https://www.int-res.com/articles/cr2003/23/c023p089.pdf"

N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

N.append(("root", "root", None, "Soon & Baliunas",
  "The 20th century's warming may be partly a natural recovery from the cold centuries of the Little Ice Age, with carbon dioxide adding to it.",
  "", SB,
  "So far, the proposition of the 20th century warming as a natural recovery since the Little Ice Age, together with an amplification by anthropogenic CO2, is plausible but not definitive",
  "The question: the climate swung between warmer and colder centuries over the past thousand years, so could today's "
  "warming be partly natural? This is the argument as Willie Soon and Sallie Baliunas made it in a peer-reviewed "
  "review in the journal Climate Research, January 2003, where they call it 'plausible but not definitive'."))
S("p_warm", "root", "Soon & Baliunas",
  "Records from around the world show the 20th century was not unusually warm or extreme compared with the past thousand years.",
  "EVIDENTIAL", SB,
  "However, the proxies show that the 20th century is not unusually warm or extreme.",
  "The same review, Climate Research, January 2003. They read earlier studies of tree rings, ice and other natural "
  "records from around the world as showing a warm period in medieval times and a cold one afterwards.")

# ---- Thread 1: was it really as warm then as now, worldwide? ----------------------
C("p_kinne", "p_warm", "Otto Kinne, publisher of Climate Research",
  "The journal's publisher: the paper's conclusions may be true, but its evidence does not convincingly show them, and the journal should have asked for changes.",
  "AUTHORITY", "https://www.int-res.com/articles/misc/CREditorial.pdf",
  "While these statements may be true, the critics point out that they cannot be concluded convincingly from the evidence provided in the paper.",
  "A formal statement by the journal's publisher, printed in Climate Research in 2003 after three of its editors "
  "resigned over the paper. It does not retract the paper or call it wrong. No published answer from the authors in a "
  "peer-reviewed journal was found.")
C("p_neukom", "p_warm", "Neukom et al.",
  "Warm and cold spells of the past 2,000 years peaked at different times in different places; the 20th century was the warmest almost everywhere at once.",
  "EVIDENTIAL", "https://doi.org/10.1038/s41586-019-1401-2",
  "By contrast, we find that the warmest period of the past two millennia occurred during the twentieth century for more than 98 per cent of the globe.",
  "A peer-reviewed study in Nature, July 2019, by a five-scientist team led by Raphael Neukom of the University of "
  "Bern, using natural temperature records from around the world. No peer-reviewed reply from the other side was found.")

# ---- Thread 2: does "it changed naturally before" mean it is natural now? ---------
C("p_schurer", "root", "Schurer, Tett & Hegerl",
  "The swings of the past 1,000 years had causes, mainly volcanic eruptions and greenhouse gases; changes in the Sun had only a small effect.",
  "EVIDENTIAL", "https://doi.org/10.1038/ngeo2040",
  "We instead conclude that solar forcing probably had a minor effect on Northern Hemisphere climate over the past 1,000 years, while, volcanic eruptions and changes in greenhouse gas concentrations seem to be the most important influence over this period.",
  "A peer-reviewed study in Nature Geoscience, 2014, by three scientists at the University of Edinburgh, comparing "
  "computer simulations of the climate with temperature records for the northern half of the world.")
C("p_connolly", "p_schurer", "Connolly et al.",
  "It depends which record of the Sun's brightness you trust: some put recent warming down mostly to people, others mostly to the Sun.",
  "EVIDENTIAL", "https://doi.org/10.1088/1674-4527/21/6/131",
  "For all five Northern Hemisphere temperature series, different TSI estimates suggest everything from no role for the Sun in recent decades (implying that recent global warming is mostly human-caused) to most of the recent global warming being due to changes in solar activity (that is, that recent global warming is mostly natural).",
  "A peer-reviewed paper in Research in Astronomy and Astrophysics, 2021, by 23 authors led by Ronan Connolly, Soon "
  "and Baliunas among them; in their words 'TSI' is the Sun's total brightness. It compares 16 records of the Sun with "
  "temperatures since the 1800s.")
C("p_chatz", "p_connolly", "Chatzistergos",
  "The record of the Sun that matched temperatures best, and gave the Sun its big role, only matched because of mistakes in how it was processed.",
  "EVIDENTIAL", "https://doi.org/10.1007/s11207-024-02262-6",
  "Overall, we find that the previously reported agreement of the HS93 TSI series to temperature on Earth was purely due to improper analysis and artefacts of the processing.",
  "A peer-reviewed study in the journal Solar Physics, February 2024, by Theodosios Chatzistergos of the Max Planck "
  "Institute for Solar System Research, naming the Connolly papers; 'HS93' is the one record of the Sun he re-examines. "
  "No published reply from the Connolly group was found.")
CAMP = {"Soon & Baliunas": "skeptic", "Otto Kinne, publisher of Climate Research": "neutral",
        "Neukom et al.": "mainstream", "Schurer, Tett & Hegerl": "mainstream", "Connolly et al.": "skeptic",
        "Chatzistergos": "mainstream"}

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
lines.append('name: "Past1000Showcase"\n')
lines.append(f"# {root[4]}")
lines.append("# Generated by generators/gen_past1000_showcase.py; edit the data there.\n")
step(("event_type", "CREATE_USER"))
step(("event_type", "CREATE_DEBATE"), ("debate_topic", root[4]), ("voice", root[3]),
     ("source_url", root[6]), ("source_excerpt", root[7]))
step(("event_type", "JOIN_DEBATE"), ("debate_id", 1))
step(("event_type", "ENTER_DEBATE"), ("debate_id", 1))
step(("event_type", "GO_TO_CLAIM"), ("claim_id", 1))
step(("event_type", "SUBMIT_EDIT_CLAIM_DESCRIPTION"), ("claim_description", root[8]))
step(("event_type", "SET_VOICE_CAMP"), ("claim_id", 1), ("voice_camp", CAMP[root[3]]))
if source_kind(root[6]):
    step(("event_type", "SET_SOURCE_KIND"), ("claim_id", 1), ("source_kind", source_kind(root[6])))
ids = {"root": 1}
next_id = 2
excerpts = [n[7] for n in N]
assert len(excerpts) == len(set(excerpts))
for key, kind, anchor, voice, text, basis, url, excerpt, desc in N[1:]:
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
    if source_kind(url):
        step(("event_type", "SET_SOURCE_KIND"), ("claim_id", next_id), ("source_kind", source_kind(url)))
    next_id += 1
lines.append("steps {")
lines.append(f'  expectations {{ check_type: "COLLECTION_SIZE" expected_count: {next_id - 1} }}')
lines.append("}")
io.open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")

parents = {n[0]: n[2] for n in N[1:]}
leaves = [k for k in parents if k not in parents.values()]
print(f"wrote {OUT}: {next_id - 1} claims")
for leaf in leaves:
    n = next(x for x in N if x[0] == leaf)
    print(f"  a branch ends with {n[3]} ({CAMP[n[3]]})")
