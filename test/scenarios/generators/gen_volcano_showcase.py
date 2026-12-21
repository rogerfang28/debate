# Emits test/scenarios/VolcanoShowcase.pbtxt: "Volcanoes put far more carbon
# dioxide into the air and oceans than people do." The simplest showcase: one
# claim, one thread, one number against another, in plain words anyone can
# follow. Built 2026-11-24 from the volcano exchange in the climate case (debate
# A), with Gerlach's clearest sentence. Every excerpt is exact and was checked
# against its page; summaries and notes are plain English. No verdict is added.
#
# How it ends: Gerlach's measured figures, then a later independent worldwide
# count (Deep Carbon Observatory, 2019) that takes in the undersea volcanoes. A
# search for a concession or correction by Plimer found none. Dec 2026: the
# Conclusion box ("on the record") added with the 2019 count. Reworded 2026-12-13 to one plain idea
# a card, with Gerlach's count of undersea volcanoes given its own card.
import io
import os
import os as _os, sys as _sys
_sys.path.insert(0, _os.path.dirname(_os.path.abspath(__file__)))
from source_kinds import kind as source_kind  # debate.Source.kind, stated per address

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "VolcanoShowcase.pbtxt")
EARTH = "https://www.earthmagazine.org/article/comment-volcanic-versus-anthropogenic-carbon-dioxide-missing-science"
LATELINE = "https://web.archive.org/web/20110302201745/http://www.abc.net.au/lateline/content/2009/s2772906.htm"

N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

N.append(("root", "root", None, "Ian Plimer",
  "Volcanoes put far more carbon dioxide into the air and oceans than people do.",
  "", EARTH,
  "Volcanoes add far more carbon dioxide to the oceans and atmosphere than humans.",
  "The question: do volcanoes, or people, put more carbon dioxide into the air each year? Ian Plimer, a geologist, "
  "said volcanoes do, in his 2009 book 'Heaven and Earth' (quoted here from a volcano scientist's article, since no "
  "open copy of the book was found)."))
C("v_monbiot", "root", "George Monbiot",
  "People produce 130 times more carbon dioxide than volcanoes, the US Geological Survey shows.",
  "AUTHORITY", LATELINE,
  "The US geological survey shows that human beings produce 130 times more carbon dioxide than volcanoes.",
  "George Monbiot, a writer for The Guardian, debating Plimer on Australian television on 15 December 2009. The U.S. "
  "Geological Survey is the American government's earth-science agency.")
C("v_plimer", "v_monbiot", "Ian Plimer",
  "More than 85 per cent of the world's volcanoes are under the sea, and nobody measures them.",
  "INFERENTIAL", LATELINE,
  "more than 85 per cent of the world's volcanoes we do not measure, we do not see, these are submarine volcanoes that release carbon dioxide and we deduce from the chemistry of the rocks how much carbon dioxide is released.",
  "Plimer's answer in the same television debate, 15 December 2009. He says the carbon dioxide from undersea volcanoes is "
  "worked out from the rocks, not measured.")
C("v_gerlach", "v_plimer", "Terry Gerlach",
  "Published estimates do count volcanoes under the sea: 150 to 270 million tonnes of carbon dioxide a year for all volcanoes.",
  "EVIDENTIAL", EARTH,
  "Published estimates based on research findings of the past 30 years for present-day global emission rates of carbon dioxide from subaerial and submarine volcanoes range from about 150 million to 270 million metric tons of carbon dioxide per year, with an average of about 200 million metric tons",
  "Terry Gerlach, a volcano scientist at the U.S. Geological Survey, in EARTH Magazine (posted January 2012), naming Plimer "
  "and his book. 'Subaerial' means on land and 'submarine' means under the sea. No reply from Plimer has been found.")
S("v_gerlach_ratio", "v_gerlach", "Terry Gerlach",
  "Even taking the highest estimate for volcanoes, people put out more than 130 times as much carbon dioxide.",
  "EVIDENTIAL", EARTH,
  "Even if you take the highest estimate of volcanic carbon dioxide emissions, at 270 million metric tons per year, human-emitted carbon dioxide levels are more than 130 times higher than volcanic emissions.",
  "The same article by Gerlach. The 270 million tonnes is the top of the range above.")
EOS = "https://eos.org/articles/human-activity-outpaces-volcanoes-asteroids-in-releasing-deep-carbon"
C("v_dco", "v_plimer", "Deep Carbon Observatory",
  "A 2019 worldwide count that takes in the sea floor puts all volcanic carbon dioxide at 280 to 360 million tonnes a year.",
  "EVIDENTIAL", EOS,
  "Volcanic regions—including fractures, faults, soil, lakes, mid-ocean ridges, and active vents—outgas 280–360 million metric tons of CO2 per year through direct venting and diffuse emissions.",
  "The Deep Carbon Observatory, a ten-year international research programme on the Earth's carbon, in its 2019 "
  "summing-up, as reported by Eos, the American Geophysical Union's news magazine, on 1 October 2019. Mid-ocean "
  "ridges are the long chains of undersea volcanoes where the sea floor spreads apart, the volcanoes Plimer said "
  "were left out. No reply from Plimer was found; searched: his later books and interviews.")
S("v_dco_ratio", "v_dco", "Deep Carbon Observatory",
  "People put out about 40 to 100 times as much carbon dioxide each year as all volcanoes together.",
  "EVIDENTIAL", EOS,
  "The research estimates that human activity annually releases into the atmosphere around 40 to 100 times as much carbon dioxide as does all volcanic activity.",
  "The same Eos report, 1 October 2019. This is a lower multiple than Gerlach's 'more than 130 times', because the "
  "volcano count is higher, but it points the same way.")
CAMP = {"Ian Plimer": "skeptic", "George Monbiot": "mainstream", "Terry Gerlach": "mainstream",
        "Deep Carbon Observatory": "mainstream"}

# ---- Conclusion (debate.Claim.conclusion) for the topic; see conclusions.py ------------
from conclusions import check as check_conclusion
CONCLUSION = {"root":
  "They agree: volcanoes on land and under the sea both give off carbon dioxide.\n"
  "They still disagree: Plimer says most volcanoes are under the sea and were left out of the count. Gerlach "
  "says published estimates do count them, and people still put out more than 130 times as much.\n"
  "It comes down to (on the record): a later worldwide count in 2019, which took in the volcanoes along the "
  "sea floor, found people put out about 40 to 100 times as much as all volcanoes. Plimer has not replied."}
for _k, _t in CONCLUSION.items():
    check_conclusion(_k, _t)
from case_tools import check_claims, plain, write_case
check_claims(N)
for _k, _t in CONCLUSION.items():
    plain(_k, _t)
excerpts = [n[7] for n in N]
assert len(excerpts) == len(set(excerpts))

# ---- Emit ----------------------------------------------------------------------
count = write_case(OUT, "VolcanoShowcase", "gen_volcano_showcase.py", N, CAMP, CONCLUSION)
last = N[-1]
print(f"wrote {OUT}: {count} claims; ends with {last[3]} ({CAMP[last[3]]})")
