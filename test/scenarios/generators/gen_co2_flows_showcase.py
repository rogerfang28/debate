# Emits test/scenarios/Co2FlowsShowcase.pbtxt: one fallacy, in seven claims (
# when two later replies to Berry and the Conclusion box were added; the card saying outright that
# nature takes back more than it gives off was added 2026-12-12, and took in the
# "simple check" card 2026-12-16: Roger found that one hard to follow; the IPCC's "several kinds of
# evidence" challenge became a source on the measurements the same day, so there is one branch
# against Berry, not two; and Berry's reply moved from Cawley's main card to the card under it, whose
# conclusion it disputes). Who else agrees with a claim
# is a source on that claim, never a card of its own (Roger, 2026-12-12). "Nature
# gives off far more CO2 each year than people do, so people can't be what is
# raising the CO2 in the air." Built 2026-11-29 from claims already checked for
# debate 92 (gen_co2_origin.py); every excerpt is exact and was checked against its
# page on 2026-11-28.
#
# Plain words for anyone: no jargon in the summaries or descriptions. The
# excerpts are the sources' own words and stay as they are. Reworded 2026-12-12 to one idea
# per card, 25 words at most.
import io
import os
import os as _os, sys as _sys
_sys.path.insert(0, _os.path.dirname(_os.path.abspath(__file__)))
from source_kinds import kind as source_kind  # debate.Source.kind, stated per address

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "Co2FlowsShowcase.pbtxt")
BERRY = "https://sciencepublishinggroup.com/article/10.11648/j.ijaos.20190301.13"
CAWLEY = "http://theoval.cmp.uea.ac.uk/publications/pdf/ef2011a.pdf"

N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
# A challenge to a STEP: how claim `child` is used for (or against) claim `parent`,
# not to either claim. Only where the excerpt is about the step.
def L(key, step_from, step_to, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "step", (step_from, step_to), voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

N.append(("root", "root", None, "Edwin Berry",
  "People are not what is raising the CO2 in the air: their share is too small to matter.",
  "", BERRY,
  "Human CO2 is insignificant to the increase of CO2 in the atmosphere.",
  "The question: nature gives off far more carbon dioxide (CO2) each year than people do, so can people really be "
  "the cause of the rise? Berry says no; the quote is from the summary of his paper. The same summary says what he thinks "
  "did it: 'Increased natural CO2 inflow has increased the level of CO2 in the atmosphere.' Edwin X. Berry (Climate "
  "Physics LLC, Montana) wrote it in a 2019 paper in the International Journal of Atmospheric and Oceanic Sciences."))
S("fact", "root", "Edwin Berry",
  "Nature gives off about 95% of the CO2 going into the air each year, and people about 5%.",
  "INFERENTIAL", BERRY,
  "The United Nations Intergovernmental Panel on Climate Change (IPCC) agrees human CO2 is only 5 percent and natural CO2 is 95 percent of the CO2 inflow into the atmosphere.",
  "The first sentence of the summary of Berry's 2019 paper: the figures his claim starts from, which he says the IPCC (the UN's "
  "climate science panel) agrees with. Cawley, below, agrees that people's share is small. The second source below is the step Berry takes "
  "from these figures to his claim: people's share of the CO2 in the air must match their share of the CO2 going in. "
  "That step is what is disputed.")
L("cawley", "fact", "root", "Gavin Cawley",
  "True, people's share is small. But the conclusion doesn't follow: nature also takes CO2 back. The rise is what goes in minus what comes out.",
  "INFERENTIAL", CAWLEY,
  "While it is certainly true that anthropogenic emissions are small compared to total environmental emissions (Fa ≈ 6.4 GtC yr−1 versus Fi ≈ 112.2 GtC yr−1), the argument is misleading because it is the difference in total emissions and total uptake that determines the rate of increase, and anthropogenic emissions are large compared with the net environmental flux (Fa ≈ 6.4 GtC yr−1 versus Fi − Fe = −2.8 GtC yr−1).",
  "In the quote, Fa is what people give off, Fi what nature gives off and Fe what nature takes back, in billion tonnes "
  "of carbon a year. People gave off about 6.4; nature took back about 2.8 more than it gave off. Gavin Cawley "
  "(University of East Anglia) wrote this in the journal Energy & Fuels, October 2011 (his own copy). The paper answers "
  "Robert Essenhigh, who argued there in 2009 that CO2 leaves the air too quickly for people's CO2 to build up. This "
  "sentence is an aside about the argument on this page, which Cawley says 'is often suggested'. The second source "
  "below is Cawley's own comparison: a wash basin with the tap running and the drain open. (This site's note: his 112.2 "
  "for what nature gives off is lower than the roughly 212 in the same paper's own diagram and the 216 on the IPCC card "
  "below. His point doesn't depend on which is used.) The third source below makes the same point: S. Fred Singer, a "
  "climate skeptic and professor emeritus at the University of Virginia, in a 2012 column (not a peer-reviewed paper) "
  "about people who use this argument; he calls them 'deniers' and sets them apart from skeptics like himself.")
S("net_sink", "cawley", "Gavin Cawley",
  "Nature takes back more CO2 than it gives off, so nature isn't what is making the total go up.",
  "INFERENTIAL", CAWLEY,
  "Unfortunately however, the conclusion is false; it is straightforward to show, with considerable certainty, that the natural environment has acted as a net carbon sink throughout the industrial era, taking in significantly more carbon than it has emitted, and so the observed rise in atmospheric CO2 cannot be a natural phenomenon.",
  "This isn't about whose CO2 is left in the air, only about what makes the total rise. (That sentence is this site's "
  "explanation, not a quote.) How Cawley shows it, in the second quote below: if nature gave off more than it took back, "
  "the air would gain more CO2 each year than people give off, and it doesn't. The IPCC card under this one has the "
  "measurements for 2010-2019. Both quotes are from his 2011 paper. In the first, 'the conclusion' is Essenhigh's, that the rise is "
  "natural, and 'the industrial era' means the years since factories began burning coal.")
S("ipcc", "net_sink", "IPCC",
  "2010-2019, in billion tonnes of carbon a year: nature gave off about 216 and took back 222. People gave off 10.9. The air gained 5.1.",
  "EVIDENTIAL", "https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-5/",
  "The CO2 emitted from human activities during the decade of 2010–2019 (decadal average 10.9 ± 0.9 PgC yr–1) was distributed between three Earth system components: 46% accumulated in the atmosphere (5.1 ± 0.02 PgC yr–1), 23% was taken up by the ocean (2.5 ± 0.6 PgC yr–1) and 31% was stored by vegetation in terrestrial ecosystems (3.4 ± 0.9 PgC yr–1) (high confidence).",
  "The figures are from the 2021 report of the Intergovernmental Panel on Climate Change (IPCC), the UN's panel that reviews climate "
  "science (Working Group I, chapter 5). The 216 and 222 are this site's sums of the arrows in the report's diagram, "
  "figure 5.12 (second source). Given off: plants, soils and fires 136.7, oceans 77.6, lakes and rivers 1.5, volcanoes "
  "0.1. Taken back: plants 142, oceans 79.5, rocks 0.3. For around 1750 the same diagram gives about 167 each way, so "
  "nature does give off more than it did, and takes back more still. The report's diagram labels "
  "that growth since 1750 as caused by people; it is counted as nature's here because it passes through plants, soils "
  "and oceans. The two big totals are estimates: the report sets "
  "what plants, soils and fires give off so that it fits the gap on land. The figures are rounded, so they don't add up "
  "exactly. In the quotes, PgC means billions of tonnes of carbon. The third source, the U.S. government's ocean and "
  "weather agency, NOAA (Climate.gov, 21 May 2025), says nature takes in about half of the CO2 from burning fuel. The "
  "fourth, from the same IPCC chapter, says other kinds of evidence point to people too; 'unequivocally' means beyond "
  "doubt.")
BERRY_SITE = "https://edberry.com/human-co2-emissions-have-little-effect-on-atmospheric-co2/"
C("berry_answer", "net_sink", "Edwin Berry",
  "Nature can take in people's CO2 and still give off more than before. That extra natural CO2 is what raised the level.",
  "INFERENTIAL", BERRY,
  "Increased natural CO2 inflow has increased the level of CO2 in the atmosphere.",
  "The first quote is the last sentence of the summary of Berry's 2019 paper. The second is from section 6.3, where he "
  "answers the IPCC's version of the claim this card challenges; its first sentence accepts that nature, overall, "
  "takes CO2 in, which he puts down to nature taking in people's CO2. Just "
  "after the quote he writes 'Nature can set its inflow as it pleases, no matter how much human inflow nature absorbs.' (That "
  "section was read in the copy on his own site, since the journal's file needs a code.) The paper cites Cawley's 2011 "
  "paper and says of it, in section 6.4, 'all Cawley's equations after his (3) are wrong'.")
C("engelbeen", "berry_answer", "Ferdinand Engelbeen",
  "Nature's big exchanges don't add to the total. People caused nearly all of the increase.",
  "INFERENTIAL", BERRY_SITE + "#comment_67171",
  "That is the result of the residence time: while (near) 100% of the increase in mass is caused by humans, a large part is replaced by natural CO2 by the huge natural exchanges, which don’t add any net CO2 mass to the atmosphere…",
  "The exchanges are the CO2 going back and forth between the air and the rest of nature. In the second quote he says what "
  "counts is the difference between what goes in and what comes out, not how much flows. Ferdinand Engelbeen, a "
  "climate skeptic, wrote this in a comment under Berry's own paper on Berry's site, June 2019; a reader's comment, not "
  "a paper. He was answering Berry's argument as a whole, not this sentence of it. They had argued it out there; in this "
  "comment, which he called his last, he wrote 'I fear that we don’t come to an agreement'. The time he names in both "
  "quotes is how long one CO2 molecule stays in the air before nature replaces it with another. '12/13/14CO2' "
  "means CO2 of every kind of carbon.")
CAMP = {"Edwin Berry": "skeptic", "Gavin Cawley": "mainstream", "IPCC": "mainstream",
        "Ferdinand Engelbeen": "skeptic"}

# Further sources for a claim, after its own: (address, the exact words there).
MORE_SOURCES = {"fact": [
 (BERRY, "The ratio of human to natural CO2 in the atmosphere must equal the ratio of the inflows."),
], "berry_answer": [
 (BERRY_SITE, "Of course, nature is a “net carbon sink” because nature absorbs human CO2 emissions. However, absorption of human CO2 has no bearing whatsoever on how much natural CO2 flows into the atmosphere."),
], "engelbeen": [
 (BERRY_SITE + "#comment_67171",
  "The atmosphere indeed is one system, but there is a tremendous difference between residence time, which is all about mass flows passing a mass of CO2 in the atmosphere and the removal of some extra 12/13/14CO2 above equilibrium, which is only possible with a difference between total inputs and outputs, no matter the absolute height of the inflows and outflows."),
], "ipcc": [
 ("https://www.ipcc.ch/report/ar6/wg1/figures/chapter-5/figure-5-12",
  "Yellow arrows represent annual carbon fluxes (in PgC yr–1) associated with the natural carbon cycle, estimated for the time prior to the industrial era, around 1750. Pink arrows represent anthropogenic fluxes averaged over the period 2010–2019."),
 ("https://www.climate.gov/news-features/understanding-climate/climate-change-atmospheric-carbon-dioxide",
  "Carbon cycle experts estimate that natural “sinks,” including plant growth and ocean absorption, remove about half of carbon dioxide humans emit into the atmosphere from fossil fuel burning."),
 ("https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-5/",
  "Multiple lines of evidence unequivocally establish the dominant role of human activities in the growth of atmospheric CO2."),
], "net_sink": [
 (CAWLEY, "If the environment were a net source, then the observed rise would exceed anthropogenic emissions (as both the natural environment and anthropogenic emissions would be contributing to the rise), however this is observed not to be the case."),
], "cawley": [
 (CAWLEY, "This is because the rate of change of the volume of a reservoir depends on the difference between total influx and total eflux, rather than on the magnitude of the fluxes."),
 ("https://www.americanthinker.com/articles/2012/02/climate_deniers_are_giving_us_skeptics_a_bad_name.html",
  "Another subgroup says that natural annual additions to atmospheric CO2 are many times greater than any human source; they ignore the natural sinks that have kept CO2 reasonably constant before humans started burning fossil fuels."),
]}

# ---- Conclusion (debate.Claim.conclusion) for the topic; see conclusions.py ------------
from conclusions import check as check_conclusion
CONCLUSION = {"root":
  "They agree: nature gives off far more CO2 each year than people do. Both say nature, overall, takes CO2 in.\n"
  "They still disagree: Cawley says that means the rise isn't from nature. Berry says extra natural CO2 still raised the "
  "level.\n"
  "It comes down to (on the record): whether nature can take CO2 in overall and still be what raised the level. The UN climate panel and "
  "NOAA find it takes in about half of what people add. Two skeptics side with Cawley: Singer says the argument "
  "ignores what nature takes back; Engelbeen says its exchanges add nothing to the total."}
for _k, _t in CONCLUSION.items():
    check_conclusion(_k, _t)

# The outline's and map's card labels (debate.Claim.list_label), six words or fewer.
# Trial, 2026-12-12: not written into the debate, so its cards show the claim itself
# (debate 99 keeps its labels, to compare). True puts them back.
USE_LABELS = False
CARD_LABEL = {
 "root":         "People aren't raising the CO2",
 "fact":         "The numbers: nature 95%, people 5%",
 "cawley":       "Nature also takes CO2 back",
 "net_sink":     "Nature takes more than it gives",
 "ipcc":         "Nature: 216 out, 222 back",
 "berry_answer": "Extra natural CO2 raised the level",
 "engelbeen":    "Nature's exchanges add nothing",
}

# ---- Checks: the plain-words rule, and the content rules -------------------------------
from case_tools import check_claims, plain
check_claims(N)
assert set(CARD_LABEL) == {n[0] for n in N}
for _k, _t in CARD_LABEL.items():
    assert len(_t.split()) <= 6, ("a label over 6 words", _k)
for _k, _t in list(CONCLUSION.items()) + list(CARD_LABEL.items()):
    plain(_k, _t)
excerpts = [n[7] for n in N] + [x for more in MORE_SOURCES.values() for _u, x in more]
assert len(excerpts) == len(set(excerpts))

# ---- Emit --------------------------------------------------------------------------------
from case_tools import write_case
count = write_case(OUT, "Co2FlowsShowcase", "gen_co2_flows_showcase.py", N, CAMP, CONCLUSION, MORE_SOURCES,
                   labels=CARD_LABEL if USE_LABELS else None)
print(f"wrote {OUT}: {count} claims")
