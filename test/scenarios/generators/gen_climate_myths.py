# Emits test/scenarios/ClimateMythsCase.pbtxt: common arguments against human-caused
# warming, gathered under the IPCC's finding that people have warmed the planet,
# each as its own subdebate built like the CO2-flows showcase (debate 94): the
# argument in its proponent's words, its fact and its step apart, the numbers a
# reader can check in their sources, the reply that names the flaw, a voice from
# the argument's own camp where one exists, and any answer from the proponent.
# Built 2026-11-29.
#
# Subdebates are taken from their own generators where they already exist, so a
# claim is checked and worded in one place:
#   1. nature's yearly CO2 vs people's      gen_co2_flows_showcase.py (debate 94)
#   2. volcanoes vs people                  gen_volcano_showcase.py (debate 89)
# Each brings its claims under a key prefix; its topic becomes the subdebate claim.
#
# Rules as everywhere: every excerpt exact, one sentence, checked against its
# page; no two claims in the debate quote the same words; plain words in the
# summaries and descriptions; no verdict wording. Rewritten 2026-12-13 the way debate
# 94 was: one plain idea a card (25 words at most, case_tools.py), a conclusion and its
# reason on separate cards, a reply that grants a claim set against the step from it, and
# a voice that only agrees kept as a source.
import io
import os
import os as _os, sys as _sys
_sys.path.insert(0, _os.path.dirname(_os.path.abspath(__file__)))

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "ClimateMythsCase.pbtxt")


def load(name):
    path = os.path.join(HERE, name)
    src = io.open(path, encoding="utf-8").read()
    ns = {"__file__": path}
    exec(compile(src.split("# ---- " + "Emit")[0], path, "exec"), ns)
    LOADED_CONCLUSIONS[name] = ns.get("CONCLUSION", {})
    LOADED_SOURCES[name] = ns.get("MORE_SOURCES", {})
    return ns["N"], ns.get("CAMP", {})
LOADED_CONCLUSIONS, LOADED_SOURCES = {}, {}


# The debate's own name, shown as a heading above the main claim (Debate.topic). Roger's
# name for it; change it here only.
NAME = "Climate myths: common arguments against human-caused warming"

TOPIC = ("root", "root", None, "IPCC",
  "People have warmed the planet: human influence has, without doubt, warmed the air, the ocean and the land.",
  "", "https://www.ipcc.ch/report/ar6/wg1/chapter/summary-for-policymakers/",
  "It is unequivocal that human influence has warmed the atmosphere, ocean and land.",
  "The question: have people caused the warming of the past 150 years? This is the finding of the UN's climate "
  "science panel, the IPCC, in its 2021 report, and under it are common arguments against it, each with its "
  "numbers, the reply, and any answer.")
CAMP = {"IPCC": "mainstream"}
N = [TOPIC]
SHOWCASE_CONCLUSION = {}
MORE_SOURCES = {}


def subdebate(prefix, generator):
    """Hang a showcase under the topic: its topic becomes a subdebate against ours.
    Its own Conclusion (for its topic) becomes the subdebate's. Claims, quotes, step
    challenges and further sources come across as they are, so the two cannot drift."""
    claims, camps = load(generator)
    CAMP.update(camps)
    if "root" in LOADED_CONCLUSIONS[generator]:
        SHOWCASE_CONCLUSION[prefix + "root"] = LOADED_CONCLUSIONS[generator]["root"]
    for key, more in LOADED_SOURCES[generator].items():
        MORE_SOURCES[prefix + key] = more
    for key, kind, anchor, voice, text, basis, url, excerpt, desc in claims:
        if kind == "root":
            N.append((prefix + "root", "challenge", "root", voice, text, "SUBDEBATE", url, excerpt, desc))
        else:
            anchor = tuple(prefix + a for a in anchor) if kind == "step" else prefix + anchor
            N.append((prefix + key, kind, anchor, voice, text, basis, url, excerpt, desc))


subdebate("flows_", "gen_co2_flows_showcase.py")
subdebate("volc_", "gen_volcano_showcase.py")


def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))
# A challenge to a STEP: how claim `step_from` is used for claim `step_to`, not to either
# claim. Only where the challenger's words grant the claim, or where the description says
# the placement is ours.
def L(key, step_from, step_to, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "step", (step_from, step_to), voice, text, basis, url, excerpt, desc))

# Claims already checked in another generator, taken by key so the words can't drift.
_LOADED = {}
def taken(generator, key):
    if generator not in _LOADED:
        _LOADED[generator] = {n[0]: n for n in load(generator)[0]}
    return _LOADED[generator][key]


# ---- 3. No warming since 1998 ----------------------------------------------------------------
EW = "https://psl.noaa.gov/csi/images/GRL2009_ClimateWarming.pdf"
CARTER = "https://geographyfieldwork.com/GlobalWarming.htm"
AR6_CH3 = "https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-3/"
C("pause", "root", "Bob Carter",
  "Global warming stopped in 1998, while people went on adding CO2 to the air.",
  "SUBDEBATE", CARTER,
  "And also, yes, this eight-year period of temperature stasis did coincide with society's continued power station and SUV-inspired pumping of yet more carbon dioxide into the atmosphere.",
  "The question: the world's temperature didn't climb above 1998's for some years after it, so did warming stop? "
  "Bob Carter, a geologist, wrote this in the Sunday Telegraph on 9 April 2006 (read here in a copy on a teaching "
  "website, since the newspaper's page could not be opened). The second source below is the article's headline.")
S("pause_fact", "pause", "Bob Carter",
  "From 1998 to 2005 the world's average temperature did not go up.",
  "EVIDENTIAL", CARTER,
  "Consider the simple fact, drawn from the official temperature records of the Climate Research Unit at the University of East Anglia, that for the years 1998-2005 global average temperature did not increase (there was actually a slight decrease, though not at a rate that differs significantly from zero).",
  "Carter's words in the same article, the figures his claim starts from. Easterling and Wehner, below, accept that "
  "the record is flat: the second source below is theirs, for the years 1998 to 2008. They dispute the step from this to "
  "'warming stopped'.")
C("pause_ipcc_data", "pause_fact", "IPCC",
  "Better records made since show more warming from 1998 to 2012 than the older records did.",
  "EVIDENTIAL", AR6_CH3,
  "Improved observational datasets since AR5 show a larger GMST trend over 1998–2012 than earlier estimates.",
  "The IPCC, the UN's climate science panel, in its 2021 report (Working Group I, chapter 3, Cross-Chapter Box 3.1); AR5 "
  "is its previous report, of 2013, and GMST is the world's average surface temperature. It speaks of 1998-2012, a longer "
  "stretch than Carter's 1998-2005. Carter died in 2016; no later word from him was found.")
L("pause_ew", "pause_fact", "pause", "Easterling & Wehner",
  "Warming can go on underneath ten or twenty flat or cooler years, because the climate also swings naturally.",
  "INFERENTIAL", EW,
  "The reality of the climate system is that, due to natural climate variability, it is entirely possible to have a period as long as a decade or two of \"cooling\" superimposed on the longer-term warming trend due to anthropogenic greenhouse gas forcing.",
  "David Easterling (NOAA's National Climatic Data Center) and Michael Wehner (Lawrence Berkeley National "
  "Laboratory), 'Is the climate warming or cooling?', Geophysical Research Letters, 2009 (read in the authors' "
  "submitted copy). They accept that 1998 to 2008 shows 'no real trend', and say what that does and doesn't show. They answer "
  "websites and news articles that made this argument, and do not name Carter.")
S("pause_start", "pause_ew", "Easterling & Wehner",
  "Leave out 1998, and the years 1999 to 2008 show a strong rise.",
  "EVIDENTIAL", EW,
  "Furthermore, if we drop 1998 and fit the trend to the period 1999-2008 we indeed get a strong, statistically significant positive trend.",
  "The same 2009 paper. It says why 1998 matters: the 1997-1998 El Niño 'contributed to unusual warmth in the global "
  "temperature for 1998 at the start of this period'.")
S("pause_nasa", "pause_start", "NASA",
  "1998 was extra hot because of a strong El Niño, a warm swing in the Pacific Ocean.",
  "EVIDENTIAL", "https://www.eurekalert.org/news-releases/814037",
  "Previously, the warmest year of the century was 1998, when a strong El Nino, a warm water event in the eastern Pacific Ocean, added warmth to global temperatures.",
  "NASA's Goddard Institute for Space Studies, news release '2005 was the warmest year in a century', 24 January 2006, "
  "as posted on EurekAlert. The second source below says the same: John Christy of the University of Alabama in "
  "Huntsville, a skeptic of high warming estimates who runs a satellite temperature record, in his university's news "
  "release of 4 January 2017 (as posted on ScienceDaily).")
C("pause_carter", "pause_ew", "Bob Carter",
  "People who call eight years too short still call the 28 years of warming up to 1998 dangerous and man-made.",
  "INFERENTIAL", CARTER,
  "Yet in the next breath, the same person will assure you that the 28-year-long period of warming which occurred between 1970 and 1998 constitutes a dangerous (and man-made) warming.",
  "Carter's own answer to the objection, in the same 2006 article: he expected to be told 'how silly to judge climate "
  "change over such a short period'. It was written before Easterling and Wehner's paper but answers its point. No "
  "later reply by Carter in his own words was found; searched: the Telegraph, Quadrant, On Line Opinion and ABC's "
  "The Drum.")
C("pause_santer", "pause_carter", "Santer et al.",
  "It takes at least 17 years of records to pick out people's effect on the world's temperature.",
  "EVIDENTIAL", "https://mural.maynoothuniversity.ie/6534/1/PT_separating%20signal.pdf",
  "Our results show that temperature records of at least 17 years in length are required for identifying human effects on global-mean tropospheric temperature.",
  "Benjamin Santer and 16 co-authors, 'Separating signal and noise in atmospheric temperature changes', a peer-reviewed "
  "paper in the Journal of Geophysical Research, 2011 (read in Maynooth University's copy). It is about the lower air "
  "measured by satellites, and does not name Carter; setting it against his 8 and 28 years is our placement. The sentence "
  "before it says a single decade of data is 'inadequate' for this.")
C("pause_rahmstorf", "pause", "Rahmstorf, Foster & Cahill",
  "The temperature data give no support to talk of a 'pause' between 1998 and 2014.",
  "INFERENTIAL", "https://iopscience.iop.org/article/10.1088/1748-9326/aa6825",
  "We find that the public discussion of time intervals within the range 1998–2014 as somehow unusual or unexpected, as indicated by terms like ‘hiatus’, ‘pause’ and ‘slowdown’, has no support in rigorous study of the temperature data.",
  "Stefan Rahmstorf, Grant Foster and Niamh Cahill, 'Global temperature evolution: recent trends and some pitfalls', "
  "a peer-reviewed paper in Environmental Research Letters, April 2017. On how such periods get chosen, they write "
  "that one 'was not randomly drawn: it was specially selected because of its low trend from many possible time "
  "intervals.'")
C("pause_ipcc", "pause", "IPCC",
  "The slowdown from 1998 to 2012 was only temporary, and a strong rise followed it.",
  "EVIDENTIAL", AR6_CH3,
  "The slower rate of GMST increase observed over 1998–2012 compared to 1951–2012 was a temporary event followed by a strong GMST increase (very high confidence).",
  "The same box of the IPCC's 2021 report. It grants that the rise was slower over those years than before, which is "
  "less than Rahmstorf and colleagues allow, and says it did not last.")
S("pause_wmo", "pause_ipcc", "World Meteorological Organization",
  "The ten years up to 2024 were all among the ten warmest on record.",
  "EVIDENTIAL", "https://wmo.int/news/media-centre/wmo-confirms-2024-warmest-year-record-about-155degc-above-pre-industrial-level",
  "The past ten years have all been in the Top Ten, in an extraordinary streak of record-breaking temperatures.",
  "The World Meteorological Organization, the UN's weather agency, news release of 10 January 2025, from six "
  "international temperature records. Its key messages: 'The past ten years 2015-2024 are the ten warmest years on "
  "record', so 1998 is not among the ten; 2024 was '1.55 °C (with a margin of uncertainty of ± 0.13 °C) above the "
  "1850-1900 average'.")
UAH = "https://www.drroyspencer.com/2025/01/uah-v6-1-global-temperature-update-for-december-2024-0-62-deg-c/"
C("pause_uah", "pause", "Roy Spencer",
  "In the satellite record of the lower air, 2024 was by far the warmest of 46 years.",
  "EVIDENTIAL", UAH,
  "As seen in the following ranking of the years from warmest to coolest, 2024 was by far the warmest in the 46-year satellite record averaging 0.77 deg. C above the 30-year mean, while the 2nd warmest year (2023) was +0.43 deg. C above the 30-year mean.",
  "Roy Spencer, a leading skeptic of high warming estimates, who runs this University of Alabama in Huntsville "
  "satellite record with John Christy, in his monthly update on his blog, 3 January 2025; a blog post. "
  "The record measures the lowest few miles of the air, not the surface. The same post gives its warming since "
  "January 1979 as 0.15°C a decade.")


# ---- 4. CO2 rose after temperature in the ice ages -------------------------------------------
SWINDLE = "https://ofcomswindlecomplaint.net/FullComplaint/p45.htm"
SEV = "https://www.realclimate.org/index.php/archives/2004/12/co2-in-ice-cores/"
C("lag", "root", "Ian Clark",
  "CO2 cannot be causing temperature changes, because it only follows them.",
  "SUBDEBATE", SWINDLE, taken("gen_climate_sourced.py", "lag")[7],
  "The question: in the ice-age records, carbon dioxide (CO2) went up after temperature did; does that mean CO2 "
  "can't cause warming? Ian Clark, a professor at the University of Ottawa who studies past Arctic climate, said so "
  "in the Channel 4 film 'The Great Global Warming Swindle' in March 2007 (transcript published by the film's "
  "critics).")
S("lag_fact", "lag", "Ian Clark",
  "As the last ice age ended, temperature rose about 800 years before CO2 did, in an Antarctic ice core.",
  "EVIDENTIAL", "https://ofcomswindlecomplaint.net/FullComplaint/p44.htm",
  "So temperature is leading CO2 by 800 years.",
  "Clark's words a moment earlier in the same film, about the Vostok ice core from Antarctica. The second source below is "
  "from the other side: William Connolley and Gavin Schmidt, climate scientists, on their blog RealClimate in March 2007, "
  "on the film's '800 years'. They accept it, near enough, and dispute what is read into it.")
C("lag_parrenin", "lag_fact", "Parrenin et al.",
  "Five Antarctic ice cores, dated more carefully, show temperature and CO2 rising at about the same time.",
  "EVIDENTIAL", "https://epic.awi.de/32547",
  "We find no significant asynchrony between them, indicating that Antarctic temperature did not begin to rise hundreds of years before the concentration of atmospheric CO2, as has been suggested by earlier studies.",
  "Frédéric Parrenin, Valérie Masson-Delmotte and co-authors, 'Synchronous Change of Atmospheric CO2 and Antarctic "
  "Temperature During the Last Deglacial Warming', a peer-reviewed paper in Science, March 2013 (abstract, in the "
  "Alfred Wegener Institute's library). 'No significant asynchrony' means no real gap in time. No reply from Clark was found.")
L("lag_sev", "lag_fact", "lag", "Jeff Severinghaus",
  "CO2 does not start the warming, but once it is under way CO2 makes it bigger.",
  "INFERENTIAL", SEV,
  "In other words, CO2 does not initiate the warmings, but acts as an amplifier once they are underway.",
  "Jeff Severinghaus, an ice-core scientist, on RealClimate, December 2004, before the film, answering what the delay in "
  "the ice cores tells us. He accepts the delay and disputes what it shows: what "
  "starts the warming at the end of an ice age is 'Some (currently unknown) process' that warms Antarctica and the "
  "ocean around it. No reply from Clark to this point was found; searched: "
  "the web for his later statements on the ice-core lag, which turned up only the film's transcript and its "
  "critics.")
S("lag_sev_numbers", "lag_sev", "Jeff Severinghaus",
  "CO2 could have caused the last five-sixths of the warming as an ice age ended, but not the first sixth.",
  "EVIDENTIAL", SEV,
  "So CO2 could have caused the last 5/6 of the warming, but could not have caused the first 1/6 of the warming.",
  "The same post by Severinghaus, December 2004, which gives the delay as 'only 800 years': CO2 began rising early "
  "in the warming, not after it.")
C("lag_shakun", "lag", "Shakun et al.",
  "Worldwide, temperature generally rose after CO2 as the last ice age ended, not before it.",
  "EVIDENTIAL", "https://doi.org/10.1038/nature10915",
  taken("gen_climate_sourced.py", "lag_shakun")[7],
  "Jeremy Shakun, Peter Clark and co-authors, a peer-reviewed paper in Nature, April 2012 (abstract), from 80 "
  "records of past temperature around the world. Antarctica warmed first, they find, because ocean currents moved "
  "heat between the northern and southern halves of the world. The second source below is the IPCC's 2021 report, which "
  "takes up this finding (Working Group I, chapter 5); 'orbitally driven' there means started by slow changes in the "
  "Earth's path around the Sun.")

# ---- 5. The climate has always changed ---------------------------------------------------------
P1000 = "gen_past1000_showcase.py"
C("past", "root", "Soon & Baliunas",
  "The 20th century's warming may be a natural recovery from the cold Little Ice Age, with CO2 adding to it.",
  "SUBDEBATE", taken(P1000, "root")[6], taken(P1000, "root")[7],
  "The question: the climate has changed many times before people, so is today's warming natural too? Willie Soon "
  "and Sallie Baliunas, astronomers at the Harvard-Smithsonian Center for Astrophysics, made the strongest "
  "published form of this in a peer-reviewed review in the journal Climate Research in January 2003, calling it "
  "'plausible but not definitive'.")
S("past_fact", "past", "Soon & Baliunas",
  "A warm period from 800 to 1300 and a cold one from 1300 to 1900 happened all around the world.",
  "EVIDENTIAL", "https://spaceflightnow.com/news/n0304/05climate/",
  "The review also confirmed that the Medieval Warm Period of 800 to 1300 A.D. and the Little Ice Age of 1300 to 1900 A.D. were worldwide phenomena not limited to the European and North American continents.",
  "The Harvard-Smithsonian Center for Astrophysics's news release on their review, April 2003 (as posted by "
  "Spaceflight Now). The other side accepts that there were warm and cold spells, but not that they came worldwide at the "
  "same time, so it disputes this claim itself.")
C("past_neukom", "past_fact", "Neukom et al.",
  "Warm and cold spells before the industrial age did not come everywhere at the same time.",
  "EVIDENTIAL", taken(P1000, "p_neukom")[6],
  "Here we use global palaeoclimate reconstructions for the past 2,000 years, and find no evidence for preindustrial globally coherent cold and warm epochs.",
  "A peer-reviewed study in Nature, July 2019, by a five-scientist team led by Raphael Neukom of the University of "
  "Bern, using natural temperature records from around the world, such as tree rings and corals. The second source below "
  "is from the same study: the 20th century was the warmest of the past 2,000 years for more than 98% of the globe. No "
  "peer-reviewed reply from the other side was found.")
C("past_schurer", "past", "Schurer, Tett & Hegerl",
  "The climate swings of the past 1,000 years came mostly from volcanoes and greenhouse gases, with the Sun probably playing a small part.",
  "INFERENTIAL", taken(P1000, "p_schurer")[6], taken(P1000, "p_schurer")[7],
  "Andrew Schurer, Simon Tett and Gabriele Hegerl of the University of Edinburgh, a peer-reviewed study in Nature "
  "Geoscience, 2014, comparing computer simulations of the climate with temperature records for the northern half "
  "of the world. It says what drove the earlier swings, so what a 'recovery' would have to come from. It does not name Soon and "
  "Baliunas; putting it against their claim is our placement.")
C("past_connolly", "past_schurer", "Connolly et al.",
  "It depends on which record of the Sun you use: some make recent warming mostly human, others mostly the Sun.",
  "EVIDENTIAL", taken(P1000, "p_connolly")[6], taken(P1000, "p_connolly")[7],
  "A peer-reviewed paper in Research in Astronomy and Astrophysics, 2021, by 23 authors led by Ronan Connolly, Soon "
  "and Baliunas among them; in their words 'TSI' is the Sun's total brightness. It compares 16 records of the Sun "
  "with temperatures since the 1800s.")
C("past_chatz", "past_connolly", "Chatzistergos",
  "The 1993 Sun record by Hoyt and Schatten matched the Earth's temperature only because of mistakes in how it was processed.",
  "EVIDENTIAL", taken(P1000, "p_chatz")[6], taken(P1000, "p_chatz")[7],
  "Theodosios Chatzistergos of the Max Planck Institute for Solar System Research, a peer-reviewed study in the "
  "journal Solar Physics, February 2024, naming the Connolly papers. 'HS93' is the one record of the Sun he "
  "re-examines, made by Hoyt and Schatten in 1993; it gave the Sun its biggest role.")
WUWT24 = "https://wattsupwiththat.com/2024/03/11/the-challenges-of-trying-to-reconstruct-changes-in-total-solar-irradiance-tsi-since-1700-a-response-to-chatzistergos-2024s-remake-of-hoyt-schatten-1993/"
C("past_ceres", "past_chatz", "CERES team",
  "Chatzistergos did not use the 1993 Sun record itself, but made new versions of it from newer data.",
  "INFERENTIAL", WUWT24,
  "Chatzistergos (2024) then decided to generate his own versions of HS93’s time series using more recent datasets.",
  "The CERES team (Ronan Connolly, Michael Connolly, Willie Soon and colleagues), in a guest post on the skeptic "
  "blog Watts Up With That?, 11 March 2024; a blog post, not a peer-reviewed reply. It says the paper 'claims to "
  "have undermined the findings of several papers involving the CERES team'.")
C("past_rc", "past_ceres", "Gavin Schmidt",
  "Soon's team accepts Chatzistergos's newer data, but wants bigger slow swings in the Sun, chosen to match the Earth's temperature.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2024/03/more-solar-shenanigans/",
  "Connolly, Soon, et al., agree that the Chatzistergos update ingredients are fine, but prefer a much larger long-term scaling (based on their stated desire to match the temperature data) than what was used in Figure 4.",
  "Gavin Schmidt on RealClimate, 'More solar shenanigans', posted 7 March 2024 and updated 15 March; a blog post. "
  "His next sentence is 'This is backwards': the size of the Sun's swing should be set by measurements of the Sun, "
  "not chosen to fit the temperatures it is meant to explain. No further reply was found.")
ARX = "https://arxiv.org/html/2607.14377"
S("past_nolarge", "past_rc", "Chatzistergos, Krivova, Owens & Egorova",
  "Brought up to date and checked against today's measurements, the Sun records with big slow swings no longer show them.",
  "EVIDENTIAL", ARX,
  "Our analysis shows that, when updated with improved modulation potential and OSF series and evaluated against modern TSI observations, these models no longer support large secular trends.",
  "Theodosios Chatzistergos, Natalie Krivova, Mathew Owens and Tatiana Egorova, 'Re-evaluating solar irradiance "
  "reconstructions: No evidence for large secular trends', a preprint on arXiv, July 2026, not yet peer-reviewed "
  "(read in its full-text page). 'Secular trends' are slow changes over centuries. Chatzistergos is a party to the "
  "argument, so this is a later reply, not an outside check. No answer from the CERES team was found.")
S("past_ceresgap", "past_connolly", "CERES team",
  "How to measure the Sun's slow changes, beyond what sunspot counts show, is still an open problem.",
  "EVIDENTIAL", WUWT24,
  "The challenge, however, was (and still is!) how to measure the long-term TSI variability that is not already captured by the sunspot number record.",
  "The CERES team, Connolly's group, in the same guest post of 11 March 2024 on Watts Up With That?; TSI is the "
  "Sun's total brightness. The second source below is from the other side of this argument: Chatzistergos and three "
  "co-authors, in their preprint of July 2026, also say the satellite record is too short to settle it.")

# ---- 6. CO2 is only 0.04% of the air -----------------------------------------------------------
CR = "https://www.govinfo.gov/link/crec/170/h/1003"
AR4FAQ = "https://eli.lehigh.edu/sites/eli.lehigh.edu/files/whatgreenhouse.pdf"
PLIMER22 = "https://www.malcolmrobertsqld.com.au/the-malcolm-roberts-show-with-ian-plimer-the-reef-isnt-dead/"
C("trace", "root", "Ian Plimer",
  "Adding traces of CO2 to air that is only 0.04% CO2 cannot drive global warming.",
  "SUBDEBATE", PLIMER22,
  "You can’t try to tell me that the traces of small amounts of carbon dioxide being added to the atmosphere, which has only got 0.04% carbon dioxide in it, can drive global warming.",
  "The question: carbon dioxide (CO2) is only a tiny part of the air, so can it really change the climate? "
  "Ian Plimer, an Australian geologist, said this as a guest on Senator Malcolm Roberts's radio show (transcript on the "
  "senator's site, 9 August 2022). The next sentence gives a second reason, not taken up here: 'Because it didn’t happen "
  "in the past.'")
S("trace_fact", "trace", "Doug LaMalfa",
  "CO2 is only 0.04% of the air, against 21% oxygen and 78% nitrogen.",
  "EVIDENTIAL", CR,
  "Carbon dioxide, I will remind you, is 0.04 percent of the entire pie of our atmosphere; oxygen, 21 percent; nitrogen, 78 percent; trace gases other than that, 0.03.",
  "Doug LaMalfa, a Republican member of the U.S. House of Representatives from California, in a speech titled 'Weaponizing CO2' on the "
  "House floor on 7 March 2024 (Congressional Record). LaMalfa mocks worry about CO2 and does not say outright that it cannot warm the planet, as "
  "Plimer does. The other side accepts the figure: the second source below is from NOAA, the U.S. "
  "government's ocean and weather agency, in May 2025, which puts CO2 at 422.8 parts in every million in 2024. What is "
  "disputed is the step from a small share to a small effect.")
L("trace_ipcc", "trace_fact", "trace", "IPCC",
  "How common a gas is does not show how much heat it traps: nitrogen and oxygen trap almost none.",
  "INFERENTIAL", AR4FAQ,
  "The two most abundant gases in the atmosphere, nitrogen (comprising 78% of the dry atmosphere) and oxygen (comprising 21%), exert almost no greenhouse effect.",
  "The IPCC, the UN's panel that reviews climate science, in its 2007 report, Frequently Asked Question 1.3, 'What is the "
  "Greenhouse Effect?' (read in a copy hosted by Lehigh University, since the IPCC's archive could not be opened). It gives the "
  "same shares LaMalfa does. It names neither LaMalfa nor Plimer; putting it against this step is our "
  "placement. No reply from either to this point was found; "
  "searched: the Congressional Record and fact-check coverage for LaMalfa, the web for Plimer.")
S("trace_schmidt", "trace_ipcc", "Schmidt, Ruedy, Miller & Lacis",
  "CO2 does about a fifth of all the heat-trapping that keeps the Earth warm.",
  "EVIDENTIAL", "https://www.giss.nasa.gov/pubs/abs/sc05400j.html",
  "With a straightforward scheme for allocating overlaps, we find that water vapour is the dominant contributor (∼50% of the effect), followed by clouds (∼25%) and then CO2 with ∼20%.",
  "Gavin Schmidt, Reto Ruedy, Ron Miller and Andy Lacis of NASA's Goddard Institute for Space Studies, 'Attribution "
  "of the present-day total greenhouse effect', a peer-reviewed paper in the Journal of Geophysical Research, 2010 "
  "(abstract on NASA's page). Water vapour does about half and clouds about a quarter. The second source below says only "
  "that CO2 warms the climate, not by how much: a July 2025 report for the U.S. Energy Department by five scientists critical "
  "of mainstream climate findings, John Christy, Judith Curry, Steven Koonin, Ross McKitrick and Roy Spencer.")
S("trace_rise", "trace", "Doug LaMalfa",
  "CO2 is a rounding error in the air, and its increase is tiny.",
  "EVIDENTIAL", CR,
  "CO2 is a rounding error in the overall atmospheric chart here, and the increase of that is minute.",
  "From later in LaMalfa's speech of 7 March 2024.")
C("trace_gcb", "trace_rise", "Global Carbon Budget",
  "The increase is large: in 2026 the air is set to hold 54% more CO2 than before industry.",
  "EVIDENTIAL", "https://globalcarbonbudget.org/fossil-co2-emissions-decrease-in-2026/",
  "The concentration of CO2 in the atmosphere is set to reach 427.7 ppm in 2026, 54% above pre-industrial levels.",
  "The Global Carbon Budget, the yearly accounting of carbon by a large international team of scientists, in its "
  "news release of 10 November 2026; a news release on its yearly peer-reviewed report. It counts the rise in CO2 "
  "itself; LaMalfa counts it against all of the air. It does not name him.")

# ---- 7. In the 1970s scientists predicted an ice age --------------------------------------------
WILL = "https://web.archive.org/web/20231120190202/https://www.washingtonpost.com/wp-dyn/articles/A20998-2004Dec22.html"
PCF = "https://nora.nerc.ac.uk/id/eprint/11584/1/2008bams2370%252E1.pdf"
INHOFE06 = "https://www.govinfo.gov/content/pkg/CREC-2006-09-25/html/CREC-2006-09-25-pt1-PgS10056.htm"
INHOFE03 = "https://www.govinfo.gov/content/pkg/CREC-2003-07-28/html/CREC-2003-07-28-pt1-PgS10012.htm"
C("cool", "root", "James Inhofe",
  "A century of swinging between cooling scares and warming scares should be a warning to those who promote climate doom today.",
  "SUBDEBATE", INHOFE06,
  "After more than a century of alternating between global cooling and warming, one would think that this media history would serve a cautionary tale for today's voices in the media and scientific community who are promoting yet another round of eco-doom.",
  "The question: in the 1970s, did scientists warn of a coming ice age, and does that make today's warnings doubtful? "
  "James Inhofe, a Republican U.S. senator from Oklahoma, in a Senate speech on 25 September 2006 (Congressional Record). Inhofe "
  "denied the human cause outright: in a Senate speech of 2003, 'the claim that global warming is caused by manmade emissions "
  "is simply untrue'. The second source below draws the same lesson: George Will, a newspaper columnist, in The Washington Post, 23 "
  "December 2004 (archived copy), praising Michael Crichton's novel 'State of Fear'.")
S("cool_panic", "cool", "James Inhofe",
  "The environmentalists alarmed about global warming today were just as alarmed about global cooling in the 1970s.",
  "EVIDENTIAL", INHOFE03,
  "No. 4, the same environmentalists who are hysterical over global warming today were just as hysterical in the 1970s over global cooling.",
  "One of five points that closed Inhofe's Senate speech of 28 July 2003 (Congressional Record). The second source below says the "
  "same of the 1970s: George Will's column of December 2004.")
S("cool_fact", "cool_panic", "James Inhofe",
  "In 1975 The New York Times reported that 'a major cooling' was widely seen as bound to happen.",
  "EVIDENTIAL", INHOFE06,
  "In 1975, the New York Times reported that ``a major cooling [was] widely considered to be inevitable.''",
  "From the 2006 speech, which also quotes Newsweek and Time from 1974 and 1975. The second source below, from George Will's column, "
  "quotes another New York Times story of that year. The third backs the cooling itself: Peterson, Connolley and Fleck, who dispute "
  "the rest below, write that new temperature records of the time did show it. 'Aerosols' are the fine particles of air pollution.")
C("cool_press", "cool_fact", "Peterson, Connolley & Fleck",
  "Journalists in the 1970s did not agree that cooling was coming, and neither did scientists.",
  "EVIDENTIAL", PCF,
  "Even cursory review of the news media coverage of the issue reveals that, just as there was no consensus at the time among scientists, so was there also no consensus among journalists.",
  "Thomas Peterson (NOAA), William Connolley and John Fleck, a peer-reviewed paper on the 1970s cooling story in the "
  "Bulletin of the American Meteorological Society, September 2008 (open copy, UK Natural Environment Research "
  "Council). It names Inhofe's 2003 Senate speech as one that leans on news stories like this, and quotes Will's column. Its example is The New York Times itself, which in 1975 ran one story "
  "saying 'major cooling may be ahead' and another headed 'Warming trend seen in climate'. No reply from Inhofe or Will was found.")
L("cool_count", "cool_panic", "cool", "Peterson, Connolley & Fleck",
  "Most scientists were not predicting cooling: of their papers from 1965 to 1979, 7 pointed to cooling and 44 to warming.",
  "EVIDENTIAL", PCF,
  "The survey identified only 7 articles indicating cooling compared to 44 indicating warming.",
  "The same 2008 paper, which counted the peer-reviewed papers of 1965-1979 on where the climate was heading. Its rule: "
  "'Our literature survey was limited to those papers projecting climate change on, or even just discussing an "
  "aspect of climate forcing relevant to, time scales from decades to a century.' The paper answers Inhofe's "
  "2003 speech by name. Inhofe spoke of environmentalists and news stories and the paper counts science, so it is set here against "
  "the step from those scares to doubting today's warnings; that placement is ours. No reply from Inhofe or Will to the count was found; searched: "
  "the web.")
S("cool_count_media", "cool_count", "Peterson, Connolley & Fleck",
  "The cooling story came from selective reading by some reporters then and some writers now.",
  "INFERENTIAL", PCF,
  "The myth’s basis lies in a selective misreading of the texts both by some members of the media at the time and by some observers today.",
  "The same paper's own summary of where the story came from.")
C("cool_richard", "cool_count", "Kenneth Richard",
  "Counting papers from 1960 to 1989, those on cooling or against the consensus come to 285.",
  "EVIDENTIAL", taken("gen_climate_sourced.py", "aer_richard")[6], taken("gen_climate_sourced.py", "aer_richard")[7],
  "Kenneth Richard on the skeptic blog NoTricksZone, 13 September 2016, naming Peterson et al.; a blog post, not a "
  "peer-reviewed paper. His count takes in papers that only described the cooling of the time, not only ones that "
  "forecast more of it, and runs over 30 years rather than 15.")
C("cool_kirtley", "cool_richard", "David Kirtley",
  "Richard's list counts a quarter of Peterson's papers twice, and calls them all 'cooling'.",
  "EVIDENTIAL", taken("gen_climate_sourced.py", "aer_kirtley")[6], taken("gen_climate_sourced.py", "aer_kirtley")[7],
  "David Kirtley on Skeptical Science, 3 May 2018; a blog post, not a peer-reviewed paper. "
  "It notes the list is "
  "numbered to 307 while claiming 285, with three papers listed twice. No reply from Richard was found.")
MCF = "https://wattsupwiththat.com/2018/11/19/the-1970s-global-cooling-consensus-was-not-a-myth/"
C("cool_mcf_agree", "cool_richard", "Angus McFarlane",
  "Several papers on Richard's list are from outside 1965 to 1979, or do not look at climate trends.",
  "EVIDENTIAL", MCF,
  "For example, several papers were either outside the 1965-1979 reference period or they emphasise the minor role of CO2 but do not consider climate trends.",
  "Angus McFarlane in a guest post on the skeptic blog Watts Up With That?, 19 November 2018, re-checking Richard's "
  "list; a blog post, not a peer-reviewed paper. McFarlane still comes to the same view of the 1970s as Inhofe, by a different count, below.")
C("cool_mcf_count", "cool_count", "Angus McFarlane",
  "A re-count for 1965 to 1979 finds clearly more papers expecting cooling than expecting warming.",
  "EVIDENTIAL", MCF,
  "It is evident from Figure 2 that, for the 1965-1979 reference period used by PCF-08, the number of cooling papers significantly outnumbers the number of warming papers.",
  "The same guest post, 19 November 2018; PCF-08 is Peterson, Connolley and Fleck's 2008 paper. He first grants "
  "their count by their own rule: plotted from their data, he writes, it 'seems to prove the contention in PCF-08'. "
  "His own count asks instead whether a paper expected cooling at all, near or far off; of 190 papers, 'the "
  "respective number of papers are 86 cooling, 58 neutral and 46 warming'. No reply to it from Peterson's side "
  "was found.")
S("cool_mcf_rule", "cool_mcf_count", "Angus McFarlane",
  "The ice ages expected in the 'cooling' papers were anywhere from a few decades to several thousand years away.",
  "INFERENTIAL", MCF,
  "Timescales for the New Ice Age vary from a few decades, through a century or two, to several millennia.",
  "The same post. Peterson's team counted only forecasts for the next decades to a century (their rule is quoted "
  "under their count above), so the two counts use different rules.")

# ---- 8. Water vapour is the main greenhouse gas -----------------------------------------------------
BALL = "https://ofcomswindlecomplaint.net/FullComplaint/p40.htm"
SPENCER14 = "https://www.drroyspencer.com/2014/09/water-vapor-feedback-and-the-global-warming-pause/"
LACIS10 = taken("gen_climate_sourced.py", "wv_lacis")[6]
C("wv", "root", "The Great Global Warming Swindle (film)",
  "CO2 is only a fairly minor greenhouse gas.",
  "SUBDEBATE", BALL,
  "What’s more, CO2 is a relatively minor greenhouse gas",
  "The question: water vapour traps more heat than CO2 does, so does CO2 matter? The narrator says this in the Channel 4 "
  "film 'The Great Global Warming Swindle', March 2007 (transcript published by the film's critics). The people interviewed "
  "in the film give the reason, below.")
S("wv_fact", "wv", "Tim Ball",
  "Water vapour is 95% of the greenhouse gases in the air, and the most important of them.",
  "EVIDENTIAL", BALL,
  "The atmosphere is made up of a multitude of gasses; a small percentage of them we call greenhouse gasses; and of that very small percentage of greenhouse gas, 95% of it is water vapour, it’s the most important greenhouse gas.",
  "Tim Ball, a retired geography professor, speaking next in the same film. Two more sources below say it is the most "
  "important: John Christy, a climate scientist at the University of Alabama in Huntsville and a skeptic of high warming "
  "estimates, straight after Ball in the film; and, from the other side, the IPCC's 2007 report, which puts CO2 second. "
  "What is disputed is the step from this to 'CO2 is minor'.")
L("wv_lacis", "wv_fact", "wv", "Lacis, Schmidt, Rind & Ruedy",
  "CO2 and gases like it set the temperature, and the temperature sets how much water vapour the air holds.",
  "INFERENTIAL", LACIS10, taken("gen_climate_sourced.py", "wv_lacis")[7],
  "Andrew Lacis, Gavin Schmidt, David Rind and Reto Ruedy of NASA's Goddard Institute for Space Studies, "
  "'Atmospheric CO2: Principal Control Knob Governing Earth's Temperature', a peer-reviewed paper in Science, "
  "October 2010 (abstract). They grant that water vapour and clouds do 75% of the trapping, and say it rests on the 25% from "
  "gases that stay in the air. They do not name the film; putting this against its step is our placement. The second source "
  "below backs only the last part, that warmth puts more water vapour in the air: Roy Spencer, a skeptic of high warming "
  "estimates, on his blog, 10 September 2014. He disputes the rest, below.")
S("wv_lacis_rain", "wv_lacis", "Lacis, Schmidt, Rind & Ruedy",
  "CO2 stays in the air, while water vapour turns to rain and falls out.",
  "EVIDENTIAL", LACIS10,
  "This is because CO2, like ozone, N2O, CH4, and chlorofluorocarbons, does not condense and precipitate from the atmosphere at current climate temperatures, whereas water vapor can and does.",
  "The same abstract, giving its reason for calling CO2 the most important greenhouse gas for the climate. 'Condense and "
  "precipitate' means turn to drops and fall.")
C("wv_spencer", "wv_lacis", "Roy Spencer",
  "Lacis's study was set up to find what it assumed: that water vapour and clouds only follow temperature.",
  "INFERENTIAL", taken("gen_climate_sourced.py", "wv_spencer")[6], taken("gen_climate_sourced.py", "wv_spencer")[7],
  "Roy Spencer, who runs a satellite temperature record and argues the climate is not very sensitive to CO2, on his "
  "own blog, 16 October 2010; a blog post. He does not back the film's conclusion: of the idea that 'carbon dioxide "
  "really does have a strong effect on the Earth's climate system', he writes 'And, in my view, it does.' His "
  "point is that natural changes in water vapour or clouds could also drive the climate.")
C("wv_lacis11", "wv_spencer", "Andrew Lacis",
  "Today's climate models do not assume that water vapour and clouds only follow temperature.",
  "INFERENTIAL", taken("gen_climate_sourced.py", "wv_lacis11")[6], taken("gen_climate_sourced.py", "wv_lacis11")[7],
  "Lacis in a guest post on Judith Curry's blog Climate Etc., 9 October 2011, naming Spencer; a blog post. He says how "
  "water vapour and clouds behave comes out of the models' physics. 'GCMs' are climate models.")
C("wv_spencer_precip", "wv_lacis11", "Roy Spencer",
  "Nobody yet understands how warming changes the making of rain, so climate models cannot include it.",
  "INFERENTIAL", SPENCER14,
  "While climate models can be tuned to produce the average amount of water vapor in the upper troposphere reasonably realistically, we do not understand how precipitation efficiency changes with warming, and so the physics cannot currently be included in climate models for the purpose of predicting climate change.",
  "Roy Spencer on his own blog, 'Water Vapor Feedback and the Global Warming Pause', 10 September 2014; a blog post. The "
  "upper troposphere is the air several miles up; 'precipitation efficiency' "
  "is how much of the water that rises comes back down as rain. His doubt is about how much extra warming the "
  "water vapour adds, not whether it follows temperature. He does not name Lacis here.")
C("wv_ar6", "wv_spencer_precip", "IPCC",
  "Satellites have seen the air grow moister, by about as much as climate models show.",
  "EVIDENTIAL", "https://www.ipcc.ch/report/ar6/wg1/downloads/report/IPCC_AR6_WGI_Chapter07.pdf",
  "Atmospheric moistening has been detected in satellite records (Section 2.3.1.3.3), it is simulated by climate models (Section 3.3.2.2), and the estimates agree within model and observational uncertainty (Soden et al., 2005; Dessler, 2013; Gordon et al., 2013; Chung et al., 2014).",
  "The IPCC's 2021 report (Working Group I, chapter 7, section 7.4.2.2, on water vapour). It does not name Spencer; "
  "it answers the question his doubt is about. No later reply from Spencer was found.")

# ---- 9. The 1930s were hotter --------------------------------------------------------------------------
HEARING = "https://www.govinfo.gov/content/pkg/CHRG-112shrg25111/html/CHRG-112shrg25111.htm"
CSSR6 = "https://web.archive.org/web/2024/https://science2017.globalchange.gov/chapter/6/"
H1999 = "https://ntrs.nasa.gov/api/citations/19990042165/downloads/19990042165.pdf"
C("hot", "root", "Jeff Sessions",
  "We are not having more extreme heat or cold now than before.",
  "SUBDEBATE", HEARING,
  "But it does suggest we are not having more extremes, either highs or lows, now than before.",
  "The question: the United States had its worst heat in the 1930s, so is today's warming nothing unusual? Jeff "
  "Sessions, then a U.S. senator from Alabama, said so at a Senate Environment and Public Works Committee hearing "
  "on 1 August 2012 (official transcript). 'It' is the count of record temperatures in his reason, below.")
S("hot_fact", "hot", "Jeff Sessions",
  "The 1930s set by far the most record highs in the United States.",
  "EVIDENTIAL", HEARING,
  "The largest number of record highs was set in the 1930s, by far.",
  "Sessions's words a moment earlier at the same hearing, where he also said 'Twenty-five out of 50 States set "
  "their record highs in the 1920s or 1930s.' The other side accepts this: the second source below is the U.S. "
  "government's Climate Science Special Report, 2017, chapter 6 (read in an archived copy, since the original site went "
  "offline in 2025). What is disputed is the step from U.S. records to the whole world.")
L("hot_hansen", "hot_fact", "hot", "Hansen, Ruedy, Glascoe & Sato",
  "The United States is only about 2% of the world, and the world as a whole has passed its 1930s temperatures.",
  "INFERENTIAL", H1999,
  "Of course year to year variability is much larger for the United States, which represents only about 2% of the world's area.",
  "James Hansen, Reto Ruedy, Jay Glascoe and Makiko Sato of NASA's Goddard Institute for Space Studies, 'GISS "
  "Analysis of Surface Temperature Change', 1999 (NASA's copy). The second source below, from the same paper, is about the "
  "world's temperature; the sentence before it grants that the United States had not got back to its 1930s level. The paper is "
  "older than Sessions's words; putting it against his step is our placement. The third source gives the same 2%: Roy "
  "Spencer, a skeptic of high warming estimates, in written testimony to the Senate, 18 July 2013. No reply from Sessions was "
  "found; searched: the hearing record and later statements and testimony on the 1930s.")
S("hot_dust", "hot_hansen", "U.S. Global Change Research Program",
  "The 1930s heat came from the Dust Bowl on the Great Plains, made worse by dry springs and badly managed farmland.",
  "EVIDENTIAL", CSSR6,
  "The decreases in the eastern half of Nation, particularly in the Great Plains, are mainly tied to the unprecedented summer heat of the 1930s Dust Bowl era, which was exacerbated by land-surface feedbacks driven by springtime precipitation deficits and land mismanagement.",
  "The same chapter of the 2017 Climate Science Special Report, on why some U.S. regions show less warming since "
  "the early 1900s than the rest: the 1930s heat belonged to one region.")
S("hot_nasa", "hot_hansen", "NASA",
  "Worldwide, the ten years up to 2024 were the ten warmest since records began around 1880.",
  "EVIDENTIAL", "https://www.nasa.gov/news-release/temperatures-rising-nasa-confirms-2024-warmest-year-on-record/",
  "2024 was Earth’s warmest year since modern record-keeping began around 1880, and the past 10 consecutive years have been the warmest 10 on record.",
  "NASA news release, 10 January 2025, from its global temperature record. The same release: 'Global temperatures in "
  "2024 were 2.30 degrees Fahrenheit (1.28 degrees Celsius) above the agency's 20th-century baseline (1951-1980)'. "
  "No year of the 1930s is among the ten.")

# ---- 10. CO2's effect is already saturated --------------------------------------------------------------
HUG = "https://www.john-daly.com/artifact.htm"
WH = "https://arxiv.org/abs/2006.03098"
KEELING = "https://science.feedback.org/how-co2-warms-earth-through-greenhouse-effect-why-co2-not-saturated-earth-atmosphere/"
C("sat", "root", "Heinz Hug",
  "Doubling the CO2 in the air can hardly cause any significant global warming.",
  "SUBDEBATE", HUG,
  "It is hardly to be expected that for CO2 doubling an increment of IR absorption at the 15 µm edges by 0.17% can cause any significant global warming or even a climate catastrophe.",
  "The question: if CO2 already absorbs nearly all the heat it can, does adding more make any difference? Heinz "
  "Hug, a German chemist, said it makes very little, in 'The Climate Catastrophe - A Spectroscopic Artifact?', "
  "published on the skeptic John Daly's website in July 1998, from his own laboratory measurements. 'IR' is infrared light, "
  "which is how heat leaves the Earth; 15 µm is CO2's main band of it.")
S("sat_80", "sat", "Heinz Hug",
  "Doubling CO2 would trap about 80 times less extra heat than the IPCC says.",
  "EVIDENTIAL", HUG, taken("gen_climate_sourced.py", "sat")[7],
  "Hug's own sum in the same 1998 article: 0.054 watts per square metre, 'and not 4.3'. 'Radiative forcing' is the extra "
  "heat-trapping.")
S("sat_full", "sat_80", "Heinz Hug",
  "CO2 already stops nearly all the heat in its main band from getting through the air.",
  "EVIDENTIAL", HUG,
  "These are extremely small transmission values which are making any greenhouse increment by CO2 doubling absolutely impossible.",
  "The same article, on what he worked out from his measurements. 'Transmission' is the share of the heat that gets through. "
  "He counts the edges of the band too, and finds they add 0.17%.")
S("sat_fact", "sat_full", "van Wijngaarden & Happer",
  "Each extra CO2 molecule now traps far less heat than the first ones did.",
  "EVIDENTIAL", WH,
  "For current atmospheric concentrations, the per-molecule forcings of the abundant greenhouse gases H2O and CO2 are suppressed by four orders of magnitude.",
  "Will van Wijngaarden and William Happer, physicists (Happer a leading skeptic of high warming estimates), "
  "'Dependence of Earth's Thermal Radiation on Five Most Abundant Greenhouse Gases', a preprint on arXiv, June "
  "2020. 'Four orders of magnitude' is ten thousand times. They back this one point, not Hug's sum, which their own "
  "calculation below does not match. The second source below, from the other side, accepts it too: Ralph Keeling of the Scripps "
  "Institution of Oceanography, May 2024.")
L("sat_keeling", "sat_fact", "sat_full", "Ralph Keeling",
  "Growing weaker is not the same as being full: there is no point where extra CO2 stops working.",
  "INFERENTIAL", KEELING,
  "But there is no hard stop, and this saturation effect, which is well understood, is built into our understanding of climate change.",
  "Ralph Keeling, in a review on the fact-checking site Science Feedback, May 2024; not a peer-reviewed paper. The sentence "
  "before this one grants that CO2 'becomes less potent'. He was answering a newer paper that makes the same argument, not "
  "Hug; putting it here is our placement.")
C("sat_pierre", "sat_full", "Raymond Pierrehumbert",
  "Modern measurements show that CO2 is nowhere near full.",
  "EVIDENTIAL", taken("gen_climate_sourced.py", "sat_pierre")[6], taken("gen_climate_sourced.py", "sat_pierre")[7],
  "Raymond Pierrehumbert (University of Chicago), 'Infrared radiation and planetary temperature', Physics Today, "
  "January 2011 (author's copy), a review of the physics. 'Spectroscopy' is measuring which light a gas takes in; "
  "'saturated' means full. He says extra CO2 still takes in more at the edges of its band and high in the thin upper air. No "
  "reply from Hug was found; searched: his 1998 paper's page and the web.")
S("sat_feldman", "sat_pierre", "Feldman et al.",
  "From 2000 to 2010, instruments in Oklahoma and Alaska measured the heat sent down by CO2 slowly growing.",
  "EVIDENTIAL", "https://www.nature.com/articles/nature14240",
  "The time series both show statistically significant trends of 0.2 W m−2 per decade (with respective uncertainties of ±0.06 W m−2 per decade and ±0.07 W m−2 per decade) and have seasonal ranges of 0.1–0.2 W m−2.",
  "Daniel Feldman and co-authors, 'Observational determination of surface radiative forcing by CO2 from 2000 to "
  "2010', a peer-reviewed paper in Nature, February 2015 (abstract). The growth was 0.2 watts per square metre every ten "
  "years. The abstract says these results confirm what theory predicts of the greenhouse effect.")
C("sat_wh", "sat_80", "van Wijngaarden & Happer",
  "A full calculation puts the extra heat trapped by more CO2 close to the figures published before.",
  "EVIDENTIAL", WH,
  "These forcing results are close to previously published values even though the calculations did not utilize either a CO2 or H2O continuum.",
  "The same 2020 preprint by van Wijngaarden and Happer, a skeptic like Hug; it does not name him. It also says doubling "
  "CO2 'increases the forcings by a few per cent' of the total; how much warming that brings is a separate "
  "question (climate sensitivity), not settled here. No reply from Hug was found.")

# ---- 11. The greenhouse effect breaks the second law of thermodynamics ------------------------------
C("law", "root", "Gerlich & Tscheuschner",
  "The greenhouse effect cannot exist: it would break a basic law of physics about heat.",
  "SUBDEBATE", taken("gen_climate_sourced.py", "sl_gt")[6], taken("gen_climate_sourced.py", "sl_gt")[7],
  "The question: heat flows from warm to cold, so how can the cold upper air warm the ground? Gerhard Gerlich and "
  "Ralf Tscheuschner, physicists, said it can't, in the International Journal of Modern Physics B, January 2009 "
  "(first posted on arXiv in 2007). The law is the second law of thermodynamics.")
S("law_heat", "law", "Gerlich & Tscheuschner",
  "Heat cannot move by itself from something cooler to something warmer.",
  "EVIDENTIAL", "https://arxiv.org/pdf/0707.1161",
  "Heat cannot move itself from a cooler body into a warmer one.",
  "How the same paper states the second law of thermodynamics, after the physicist Rudolf Clausius (arXiv copy). Nobody here "
  "disputes the law; what is disputed is the step from it to 'no greenhouse effect'.")
L("law_halpern", "law_heat", "law", "Halpern et al.",
  "Some heat comes down from the cold air, but more goes up from the warm ground, so no law is broken.",
  "INFERENTIAL", taken("gen_climate_sourced.py", "sl_halpern")[6], taken("gen_climate_sourced.py", "sl_halpern")[7],
  "Joshua Halpern, Chris Colose, Chris Ho-Stuart, Joel Shore, Arthur Smith and Jörg Zimmermann, a peer-reviewed "
  "comment in the same journal, April 2010 (abstract), answering Gerlich and Tscheuschner by name.")
S("law_ipcc", "law_halpern", "IPCC",
  "The air sends about 342 watts of heat down to each square metre of ground, more than the 185 from sunlight.",
  "EVIDENTIAL", "https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-7/",
  "Current best estimates for downward solar and thermal radiation at Earth’s surface are approximately 185 W m–2 and 342 W m–2, respectively (Figure 7.2).",
  "The IPCC's 2021 report, Working Group I, chapter 7, 'The Earth's Energy Budget'. 'Thermal radiation' is the heat "
  "the air gives off; this downward flow is what the greenhouse effect adds.")
C("law_gt", "law_halpern", "Gerlich & Tscheuschner",
  "Halpern's comment misstates our argument, so it has no scientific value.",
  "INFERENTIAL", taken("gen_climate_sourced.py", "sl_gt_r")[6], taken("gen_climate_sourced.py", "sl_gt_r")[7],
  "Gerlich and Tscheuschner's reply in the same issue, April 2010 (abstract). It also says Halpern and colleagues do not "
  "define the greenhouse effect they defend, and calls CO2's influence on climate "
  "'non-measurable, i.e., physically non-existing'. No answer from Halpern and colleagues to this charge was found; searched: the web.")
L("law_spencer", "law_heat", "law", "Roy Spencer",
  "A cooler object can still keep a warm one warmer, the way a blanket cooler than your skin does.",
  "INFERENTIAL", taken("gen_climate_sourced.py", "sl_spencer")[6],
  "The blanket stays cooler than your skin, but it nevertheless makes your skin warmer than if the cooler blanket was not there.",
  "Roy Spencer, a leading skeptic of high warming estimates, 'Yes, Virginia, Cooler Objects Can Make Warmer Objects "
  "Even Warmer Still', on his own blog, 23 July 2010, written in reply to emails invoking the second law; a blog post. The "
  "cooler object slows the warm one's loss of heat. The second source below, from the same post, grants that heat itself always "
  "flows from warmer to cooler. "
  "He answers the argument rather than naming Gerlich and Tscheuschner. No reply from them was found.")

CAMP.update({
    "Ian Clark": "skeptic", "Jeff Severinghaus": "mainstream",
    "Shakun et al.": "mainstream", "Soon & Baliunas": "skeptic", "Neukom et al.": "mainstream",
    "Schurer, Tett & Hegerl": "mainstream", "Connolly et al.": "skeptic", "Chatzistergos": "mainstream",
    "CERES team": "skeptic", "Gavin Schmidt": "mainstream",
    "Bob Carter": "skeptic", "NASA": "mainstream", "Easterling & Wehner": "mainstream", "Santer et al.": "mainstream",
    "World Meteorological Organization": "mainstream", "Rahmstorf, Foster & Cahill": "mainstream",
    "Doug LaMalfa": "skeptic", "Schmidt, Ruedy, Miller & Lacis": "mainstream", "Global Carbon Budget": "mainstream",
    "James Inhofe": "skeptic", "Ian Plimer": "skeptic", "Peterson, Connolley & Fleck": "mainstream", "Kenneth Richard": "skeptic",
    "David Kirtley": "mainstream", "The Great Global Warming Swindle (film)": "skeptic", "Tim Ball": "skeptic",
    "Lacis, Schmidt, Rind & Ruedy": "mainstream", "Andrew Lacis": "mainstream", "Roy Spencer": "skeptic",
    "Heinz Hug": "skeptic", "van Wijngaarden & Happer": "skeptic", "Ralph Keeling": "mainstream",
    "Raymond Pierrehumbert": "mainstream", "Feldman et al.": "mainstream", "Gerlich & Tscheuschner": "skeptic",
    "Halpern et al.": "mainstream", "Jeff Sessions": "skeptic", "U.S. Global Change Research Program": "mainstream",
    "Hansen, Ruedy, Glascoe & Sato": "mainstream",
    "Parrenin et al.": "mainstream", "Chatzistergos, Krivova, Owens & Egorova": "mainstream",
    "Angus McFarlane": "skeptic",
})

# Further sources for a claim, after its own: (address, the exact words there). Someone who
# merely agrees with a claim is a source on it, never a card (Roger, 2026-12-12); the claim's
# description says who it is and how much of the claim it backs.
MORE_SOURCES.update({
 "pause": [(CARTER, "There IS a problem with global warming... it stopped in 1998")],
 "pause_fact": [(EW,
  "It is true that if we fit a linear trend line to the annual global land-ocean surface air temperature (Smith et al. 2005) shown in Figure 1 for the period 1998 to 2008 there is no real trend, even though global temperatures remain well above the long-term average.")],
 "pause_nasa": [("https://sciencedaily.com/releases/2017/01/170104130257.htm",
  "Both 1998 and 2016 are anomalies, outliers, and in both cases we have an easily identifiable cause for that anomaly: A powerful El Niño Pacific Ocean warming event.")],
 "lag_fact": [("https://www.realclimate.org/index.php/archives/2007/03/swindled/",
  "Not quite as true as they said, but basically correct; however they misinterpret it.")],
 "lag_shakun": [("https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-5/",
  "Atmospheric CO2 led reconstructed global average temperature by several centuries (Shakun et al., 2012), corroborating the importance of CO2 as an amplifier of orbitally driven warming.")],
 "past_neukom": [(taken(P1000, "p_neukom")[6], taken(P1000, "p_neukom")[7])],
 "past_ceresgap": [(ARX,
  "The satellite-era TSI record spans only a limited range of long-term solar variability and therefore may not fully constrain possible centennial-scale changes in the quiet Sun.")],
 "trace_fact": [("https://content-drupal.climate.gov/news-features/understanding-climate/climate-change-atmospheric-carbon-dioxide",
  "Based on the annual analysis from NOAA’s Global Monitoring Lab, global average atmospheric carbon dioxide was 422.8 parts per million (“ppm,” for short) in 2024, a new record high.")],
 "trace_schmidt": [("https://www.energy.gov/sites/default/files/2025-07/DOE_Critical_Review_of_Impacts_of_GHG_Emissions_on_the_US_Climate.pdf",
  "Carbon dioxide also acts as a greenhouse gas, exerting a warming influence on climate and weather [Section 3.1].")],
 "cool": [(WILL, "Because Crichton remembers yesterday's discarded certitudes, millions of his readers will be wholesomely skeptical of today's.")],
 "cool_panic": [(WILL, taken("gen_climate_sourced.py", "aer_will")[7])],
 "law_spencer": [(taken("gen_climate_sourced.py", "sl_spencer")[6], taken("gen_climate_sourced.py", "sl_spencer")[7])],
 "cool_fact": [(WILL, "The New York Times (Aug. 14, 1975) reported \"many signs\" that \"Earth may be heading for another ice age.\""),
  (PCF,
  "Meanwhile, newly created global temperature series showed cooling since the 1940s, and other scientists were looking to aerosols to explain the change.")],
 "wv_fact": [(BALL, "Water vapour is a greenhouse gas – by far the most important greenhouse gas."),
  (AR4FAQ, "Water vapour is the most important greenhouse gas, and carbon dioxide (CO2) is the second-most important one.")],
 "wv_lacis": [(SPENCER14,
  "Increasing surface temperatures cause more evaporation which by itself increases the water vapor content of the atmosphere.")],
 "hot_fact": [(CSSR6, "The Dust Bowl era of the 1930s remains the peak period for extreme heat.")],
 "hot_hansen": [(H1999,
  "This contrasts with global temperatures, which have climbed far above the levels of the first half of this century."),
  ("https://www.drroyspencer.com/wp-content/uploads/Spencer_EPW_Written_Testimony_7_18_2013_updated.pdf",
  "This is not surprising since the contiguous U.S. covers only about 2% of the Earth, and persistent regional weather patterns – warm or cold – are responsible for most record weather events.")],
 "sat_fact": [(KEELING,
  "It’s true that CO2 becomes less potent as a greenhouse gas as levels continue to rise, due to an effect known as ‘band saturation’.")],
})

# ---- Conclusions ---------------------------------------------------------------------------
# One box per subdebate (debate.Claim.conclusion), hand-written in plain words; see
# conclusions.py for the guard and the three ways a box may end. A subdebate taken
# from a showcase brings the showcase's own box.
from conclusions import check as check_conclusion
CONCLUSION = dict(SHOWCASE_CONCLUSION)
CONCLUSION.update({
 "pause":
  "They agree: in the records of the time, the world's temperature did not go up from 1998 to 2005, and 1998 was extra hot because of an El Niño.\n"
  "They still disagree: Carter said those flat years meant warming had stopped. His critics say ten or twenty flat "
  "years can hide a rise that is still going on.\n"
  "It comes down to (on the record): what came next. In the satellite record run by Roy Spencer, a skeptic, 2024 was by far "
  "the warmest of 46 years. In the surface records, the ten warmest years are 2015 to 2024.",
 "lag":
  "They agree: in an Antarctic ice core, temperature went up before CO2 did, by about 800 years as Clark gives it.\n"
  "They still disagree: Clark says that means CO2 can't cause warming. Severinghaus says something else started the "
  "warming, and then CO2 made it bigger.\n"
  "It comes down to (on the record): the ice and other old records. Five Antarctic ice cores, dated more carefully, show the "
  "two rising together (Parrenin). Eighty records from around the world show temperature mostly rising after CO2 (Shakun).",
 "past":
  "They agree: the Sun's brightness has been measured from space for only a few decades. Before that it has to be "
  "worked out from clues, such as counts of sunspots.\n"
  "They still disagree: Soon's team uses Sun records with big slow swings, which could explain much of the "
  "warming. Their critics say records checked against today's measurements don't show such swings.\n"
  "It comes down to (a missing measurement): nobody could measure the Sun's brightness from space before satellites, "
  "and both sides say in their own words that this gap leaves room for doubt.",
 "trace":
  "They agree: CO2 is a tiny part of the air, about 4 parts in every 10,000.\n"
  "They still disagree: Plimer says so little CO2 cannot drive warming. The IPCC says how common a gas is does not show "
  "how much heat it traps, and the Global Carbon Budget says CO2 is up 54% since before industry.\n"
  "It comes down to (on the record): whether so little CO2 can matter. Five scientists critical of mainstream climate "
  "findings wrote for the U.S. Energy Department in 2025 that CO2 does warm the climate.",
 "cool":
  "They agree: in the 1970s the world had been cooling for some decades, and some newspapers wrote of a coming ice age.\n"
  "They still disagree: Inhofe says those scares are a reason to doubt today's warnings. Peterson says scientists mostly expected warming, and counts 7 papers for cooling and 44 "
  "for warming. McFarlane, a skeptic, counts 86 and 46.\n"
  "It comes down to (a question of what to count): Peterson counts papers looking ahead a few decades, up to a century. McFarlane "
  "also counts ice ages thousands of years away, and grants that by Peterson's rule warming comes out ahead.",
 "wv":
  "They agree: water vapour is the most important greenhouse gas, and warmth puts more of it in the air.\n"
  "They still disagree: the film says that makes CO2 minor. Lacis says CO2 sets the temperature, and the temperature "
  "sets how much water vapour there is.\n"
  "It comes down to (on the record): whether CO2 matters much. Roy Spencer, a skeptic who disputes Lacis's study, "
  "still wrote that in his view CO2 does have a strong effect on the climate.",
 "hot":
  "They agree: the 1930s Dust Bowl years are still the peak for extreme heat in the United States.\n"
  "They still disagree: Sessions says this shows extremes are no worse now. Hansen says the United States "
  "is only about 2% of the world, and the world as a whole has passed its 1930s temperatures.\n"
  "It comes down to (on the record): the world's temperature, not one country's. Roy Spencer, a skeptic, also wrote that the "
  "United States is only about 2% of the Earth, and NASA found the ten years up to 2024 the warmest worldwide.",
 "sat":
  "They agree: each extra bit of CO2 traps less heat than the bit before it.\n"
  "They still disagree: Hug says CO2's main band is nearly full, so doubling CO2 adds about 80 times less than the IPCC "
  "says. Pierrehumbert says it is nowhere near full.\n"
  "It comes down to (on the record): William Happer, a skeptic like Hug, did the sum himself and got close to the figures "
  "published before. Instruments on the ground also measured the heat sent down by CO2 growing from 2000 to 2010.",
 "law":
  "They agree: heat flows from warmer things to cooler ones.\n"
  "They still disagree: Gerlich and Tscheuschner say that rules out a greenhouse effect. Halpern says more heat goes up from the "
  "ground than comes down from the air, so no law is broken. They say he misstates their argument.\n"
  "It comes down to (on the record): whether something cooler can keep something warm hotter. Roy Spencer, a skeptic, "
  "wrote that it can and does, as a blanket does.",
})

# ---- Checks ------------------------------------------------------------------------------
from case_tools import check_claims, plain, write_case
# No AGREES here: a voice that only agrees is a source (MORE_SOURCES).
VALID = {"SUBDEBATE", "EVIDENTIAL", "AUTHORITY", "DEFINITIONAL", "NORMATIVE", "INFERENTIAL"}
keys = [n[0] for n in N]
by_kind = {n[0]: n[5] for n in N}
AGREED_ON_RECORD = set()  # parts OneSided.h finds conceded or held by both camps: none in 98
assert len(keys) == len(set(keys)), "duplicate keys"
check_claims(N)
for n in N:
    assert "myth" not in (n[4] + n[8]).lower(), ("a verdict word", n[0])
excerpts = [n[7] for n in N] + [x for more in MORE_SOURCES.values() for _u, x in more]
assert len(excerpts) == len(set(excerpts)), "two claims quote the same words"
assert set(MORE_SOURCES) <= set(keys), set(MORE_SOURCES) - set(keys)
links = {(n[0], n[2]) for n in N[1:] if n[1] != "step"} | {(n[0], n[2][1]) for n in N[1:] if n[1] == "step"}
for i, n in enumerate(N[1:], 1):
    ends = n[2] if n[1] == "step" else (n[2],)
    assert n[5] in VALID, (n[0], n[5])
    assert (n[5] == "SUBDEBATE") == (n[2] == "root"), ("subdebates hang from the topic, and only they", n[0])
    assert all(e in keys[:i] for e in ends), ("parent first", n[0])
    assert n[1] != "step" or n[2] in links, ("a step is a link that exists", n[0])
    assert n[3] in CAMP, ("voice without a camp", n[3])
subdebates = [k for k in keys if by_kind[k] == "SUBDEBATE"]
assert set(CONCLUSION) == set(subdebates), ("every subdebate has a box, and only they", set(CONCLUSION) ^ set(subdebates))
for key, text in CONCLUSION.items():
    check_conclusion(key, text, on_record=key in AGREED_ON_RECORD)
    plain(key, text)

# ---- Emit --------------------------------------------------------------------------------
count = write_case(OUT, "ClimateMythsCase", "gen_climate_myths.py", N, CAMP, CONCLUSION, MORE_SOURCES, debate_name=NAME)
print(f"wrote {OUT}: {count} claims, {len(subdebates)} subdebates, {sum(1 for n in N if n[1] == 'step')} step challenges, "
      f"{sum(len(m) for m in MORE_SOURCES.values())} further sources")
