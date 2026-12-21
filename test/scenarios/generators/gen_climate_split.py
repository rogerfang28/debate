# Emits the climate question as three debates, one per claim, from the claims in
# gen_climate_sourced.py (which keeps emitting the single combined case):
#
#   A  ClimateA_Cause     Humans are a cause of the warming since the late 1800s.
#   B  ClimateB_Share     Humans have caused essentially all of the warming since the late 1800s.
#   C  ClimateC_Extremes  Human-caused warming is already worsening weather extremes.
#
# One headline mixed a near-agreed claim (humans are a cause) with the real
# fight (all of it, and the extremes), so it read as 50-50. Split 2026-11-22.
#
# Each subdebate below is a strand of the combined case moved up to answer its
# topic directly; everything under it comes along unchanged. A also gets the
# common ground: five points with real quotes from both camps.
#
# Every voice's camp is stated here (CAMP), never guessed from their claims:
# "mainstream" (argues with the IPCC's main findings in these debates),
# "skeptic" (argues against them), or "neutral" (judged conduct, not the science).
import io
import os
import re
import os as _os, sys as _sys
_sys.path.insert(0, _os.path.dirname(_os.path.abspath(__file__)))
from source_kinds import kind as source_kind  # debate.Source.kind, stated per address

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "gen_climate_sourced.py")

src = io.open(SRC, encoding="utf-8").read()
ns = {"__file__": SRC}
exec(compile(src.split("# ---- " + "Emit")[0], SRC, "exec"), ns)  # written so tools can split this file at its own Emit
BASE = list(ns["N"])
IPCC_SPM = ns["IPCC_SPM"]

N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

# ---- The three topics ------------------------------------------------------------
TOPICS = {
    "A": ("ClimateA_Cause", "Humans are a cause of the warming since the late 1800s."),
    "B": ("ClimateB_Share", "Humans have caused essentially all of the warming since the late 1800s."),
    "C": ("ClimateC_Extremes", "Human-caused warming is already worsening weather extremes."),
}
def note(part):
    others = [f'"{TOPICS[p][1]}"' for p in "ABC" if p != part]
    return (f"Part {'ABC'.index(part) + 1} of 3 on the climate question. The other two debates are "
            f"{others[0]} and {others[1]}")

# ---- Which strand answers which topic -----------------------------------------------
# key -> (topic, "S" for it / "C" against it). Everything under a key goes with it.
PROMOTE = {
    # A: is the warming ours at all?
    "cons": ("A", "S"),         # Cook's 97%, with George Will's 1970s branch inside
    "lag": ("A", "C"),          # CO2 follows temperature in the ice cores
    "co2_harde": ("A", "C"),    # the CO2 rise is mostly natural
    "vol_plimer": ("A", "C"),   # volcanoes emit more CO2 than people
    "sat": ("A", "C"),          # CO2's absorption is saturated
    "wv_ball": ("A", "C"),      # water vapour, not CO2
    "sl_gt": ("A", "C"),        # the greenhouse effect breaks the second law
    "pc_moore": ("A", "C"),     # an ice age at ten times today's CO2
    "aer_ball": ("A", "C"),     # 1940-70 cooled while CO2 rose
    # B: is it essentially all of it?
    "r_attr": ("B", "S"),       # IPCC attribution, with the Sun, cosmic rays, hot spot, method, aerosols
    "r_ecs": ("B", "S"),        # IPCC sensitivity, with Lewis/Sherwood, clouds, Hansen, past climates
    "nat": ("B", "C"),          # natural ocean cycles
    "rec": ("B", "C"),          # the thermometer record overstates it
    "hs": ("B", "C"),           # the hockey stick
    "pz": ("B", "C"),           # the pause
    # C: is it already worsening the weather?
    "r_ext": ("C", "S"),        # IPCC: affecting extremes in every region
    "ext_heat": ("C", "S"),     # hot extremes
    "wf_ipcc": ("C", "S"),      # fire weather
    "doe": ("C", "C"),          # the DOE report: no U.S. trends
    "ext_tc": ("C", "C"),       # tropical cyclones
    "ext_emerge": ("C", "C"),   # no emerged signal outside heat
    "ext_loss": ("C", "C"),     # disaster losses
    "wf_lomborg20": ("C", "C"), # the world burns less
}

# ---- Common ground for A: points both camps accept, in their own words --------------
# Each point is a subdebate for topic A in a mainstream voice, with skeptics'
# own words under it conceding the same thing (research 2026-11-22). Point 4 has
# one skeptic voice: none other was found saying it first-hand. Only first-hand
# statements count: Pielke on heat waves was dropped because he reports the IPCC's
# finding rather than stating it himself.
DOE_REPORT = ns["DOE_REPORT"]
# ---- G1. CO2 traps heat
S("gnd_1", "rootA", "Met Office",
  "Burning fossil fuels puts carbon dioxide into the air, which traps heat and warms the planet.",
  "AUTHORITY", "https://www.metoffice.gov.uk/weather/climate-change/causes-of-climate-change",
  "When burnt, fossil fuels release carbon dioxide into the air, causing the planet to heat up.",
  "The UK's national weather service, 'Causes of climate change' (undated page, opened November 2026). The same page: 'without greenhouse gases, Earth would be about 30 degrees colder than it is today.'")
S("gnd_1_lhk", "gnd_1", "Lindzen, Happer & Koonin",
  "CO2 is a greenhouse gas and does cause some warming, though only a small amount.",
  "INFERENTIAL", "https://mma.prnewswire.com/media/2390540/Lindzen_Happer_Koonin_Court_of_Appeal_The_Hague.pdf",
  "CO2 is a greenhouse gas, but only causes a small amount of warming.",
  "Expert opinion for the Hague Court of Appeals in Shell v. Milieudefensie, 30 November 2023 (section D). The same document argues CO2 is 'saturated' (see sat_hague). All three are leading skeptics: Lindzen (MIT) and Happer (Princeton) dispute high sensitivity, and Koonin wrote 'Unsettled'. It concedes the effect while disputing how big it is.")
S("gnd_1_doe", "gnd_1", "DOE Climate Working Group",
  "Carbon dioxide is a greenhouse gas that exerts a warming influence on climate.",
  "INFERENTIAL", DOE_REPORT,
  "Carbon dioxide also acts as a greenhouse gas, exerting a warming influence on climate and weather",
  "Executive summary, July 2025, by Christy, Curry, Koonin, McKitrick and Spencer, the report written to back repeal of the endangerment finding. The report disputes how much warming follows, not that some does.")
# ---- G2. The world has warmed about 1°C since the late 1800s
S("gnd_2", "rootA", "NOAA",
  "Global average surface temperature has risen about 1°C (2°F) since the pre-industrial era of 1850-1900.",
  "EVIDENTIAL", "https://www.climate.gov/news-features/understanding-climate/climate-change-global-temperature",
  "The roughly 2-degree-Fahrenheit (1-degree-Celsius) increase in global average surface temperature that has occurred since the pre-industrial era (1850-1900 in NOAA's record)",
  "NOAA Climate.gov, 'Climate Change: Global Temperature', 29 May 2025 (the opening words of a longer sentence). The same page quotes the IPCC's 1.1°C above 1850-1900 for 2011-2020.")
S("gnd_2_whitehouse", "gnd_2", "David Whitehouse",
  "The world has certainly warmed: global temperatures are over one degree above pre-industrial levels.",
  "EVIDENTIAL", "https://spectator.com/article/the-death-of-the-global-warming-pause-has-been-greatly-exaggerated/",
  "Global temperatures are over one degree C above pre-industrial levels",
  "The Spectator, 6 January 2017, the article in pz_wh_spec. Whitehouse is the science editor of the Global Warming Policy Foundation, a skeptic think tank, and argues the pause was real. The sentence before: 'The world has certainly warmed up'.")
S("gnd_2_doe", "gnd_2", "DOE Climate Working Group",
  "Warming over the 20th century was only about 1°C.",
  "EVIDENTIAL", DOE_REPORT,
  "For comparison 20th century warming was only about 1.0°C.",
  "Section 5.1, July 2025. It concedes the warming while calling it small ('only').")
# ---- G3. The CO2 rise comes from burning fossil fuels
S("gnd_3", "rootA", "NOAA",
  "CO2 is rising mostly because of the fossil fuels people have burned since the Industrial Revolution.",
  "EVIDENTIAL", "https://www.climate.gov/news-features/understanding-climate/climate-change-atmospheric-carbon-dioxide",
  "Carbon dioxide concentrations are rising mostly because of the fossil fuels that people have been burning for energy since the start of the Industrial Revolution.",
  "NOAA Climate.gov, 'Climate Change: Atmospheric Carbon Dioxide', 21 May 2025. The same page says natural sinks remove about half of what humans emit.")
S("gnd_3_spencer", "gnd_3", "Roy Spencer",
  "Atmospheric CO2 keeps rising mainly because of human emissions, now chiefly from China and India.",
  "EVIDENTIAL", "https://www.drroyspencer.com/2023/04/co2-budget-model-update-through-2022-humans-keep-emitting-nature-keeps-removing/",
  "Atmospheric CO2 concentrations continue to rise, mainly due to emissions from China and India whose economies are rapidly growing.",
  "His blog, 13 April 2023, 'CO2 Budget Model Update Through 2022: Humans Keep Emitting, Nature Keeps Removing'. Spencer co-runs the UAH satellite record, co-wrote the DOE report and argues climate sensitivity is low. He disputes how fast nature removes CO2, not where it comes from.")
S("gnd_3_doe", "gnd_3", "DOE Climate Working Group",
  "Human CO2 emissions are raising the amount of CO2 in the air, and some of it stays for centuries.",
  "EVIDENTIAL", DOE_REPORT,
  "Those emissions are increasing the concentration of CO2 in the atmosphere through a complex and variable carbon cycle, where some portion of the additional CO2 persists in the atmosphere for centuries.",
  "Executive summary, July 2025. 'Those emissions' are the 'anthropogenic carbon dioxide (CO2) and other greenhouse gas emissions' of the sentence before.")
# ---- G4. Humans caused at least about half of the warming since about 1950
S("gnd_4", "rootA", "U.S. Global Change Research Program",
  "Humans caused at least about half of the warming since the mid-20th century: they are extremely likely its dominant cause.",
  "AUTHORITY", "https://web.archive.org/web/20250101034000/https://science2017.globalchange.gov/chapter/executive-summary/",
  "This assessment concludes, based on extensive evidence, that it is extremely likely that human activities, especially emissions of greenhouse gases, are the dominant cause of the observed warming since the mid-20th century.",
  "Climate Science Special Report (Fourth National Climate Assessment, Volume I), executive summary, November 2017, by 13 federal agencies. Wayback Machine copy; the original site went offline in 2025. Worded as 'at least about half' because that is as far as the skeptic quote found goes; 'dominant' means more than half. Skeptics searched with no first-hand statement of a large human share found: Roy Spencer, Patrick Michaels, John Christy, Roger Pielke Jr., Bjorn Lomborg, Nic Lewis.")
S("gnd_4_curry", "gnd_4", "Judith Curry",
  "The most likely split of the warming since 1950 is about 50-50: roughly half human-caused, half natural.",
  "INFERENTIAL", "https://judithcurry.com/2014/08/24/the-50-50-argument/",
  "the most likely split between natural and anthropogenic causes to recent global warming is about 50-50",
  "'The 50-50 argument', Climate Etc., 24 August 2014. Curry is a known critic of the IPCC's attribution and co-wrote the DOE report. This concedes a large human share while disputing its size (the IPCC says more than half, best estimate all of it). No second skeptic was found saying a large human share first-hand.")
# ---- G5. Hot extremes and heat waves have increased
S("gnd_5", "rootA", "U.S. Global Change Research Program",
  "Extreme heat is becoming more frequent and more intense across most continental regions of the world.",
  "EVIDENTIAL", "https://web.archive.org/web/20250101034000/https://science2017.globalchange.gov/chapter/executive-summary/",
  "The frequency and intensity of extreme heat and heavy precipitation events are increasing in most continental regions of the world",
  "Climate Science Special Report, executive summary, November 2017 (very high confidence). For the U.S. it grants that 'the Dust Bowl era of the 1930s remains the peak period for extreme heat'.")
S("gnd_5_lomborg", "gnd_5", "Bjorn Lomborg",
  "Global warming clearly makes heat waves worse.",
  "EVIDENTIAL", "https://gulftoday.ae/Opinion/2023/09/17/No-need-to-panic-over-climate-change",
  "Heat waves are clearly made worse by global warming.",
  "Syndicated column (Tribune News Service), 'No need to panic over climate change', Gulf Today, 17 September 2023. Lomborg is a well-known critic of climate alarm; he concedes the point, then argues cold kills far more people and adaptation matters more.")
GROUND = list(N)

CAMP = {}
for v in ["Andrew Montford", "Anthony Watts", "Bjorn Lomborg", "CERES team", "Christopher Booker",
          "DOE Climate Working Group", "David Legates", "David Rose", "David Whitehouse", "Don Easterbrook",
          "Douglass, Christy, Pearson & Singer", "George Will", "Gerlich & Tscheuschner", "Gisela Müller-Plath",
          "Heinz Hug", "Henrik Svensmark", "Hermann Harde", "Ian Clark", "Ian Plimer", "Javier Vinós",
          "John Christy", "Judith Curry", "Ka-Kit Tung", "Kenneth Richard", "Larry Hamlin",
          "Lindzen, Happer & Koonin", "McIntyre & McKitrick", "McKitrick, McIntyre & Herman", "Nic Lewis",
          "Patrick Michaels", "Patrick Moore", "Richard Lindzen", "Richard Tol", "Roger Pielke Jr.",
          "Ronan Connolly", "Ross McKitrick", "Roy Spencer", "S. Fred Singer", "Sergey Kravtsov",
          "Shaviv & Veizer", "Soon & Baliunas", "Steve McIntyre", "Tim Ball", "Willie Soon", "Willis Eschenbach",
          "Steven Koonin", "William Happer"]:
    CAMP[v] = "skeptic"
for v in ["House of Commons Science and Technology Committee", "IPSO", "Muir Russell review",
          "Penn State University", "Wolfgang Wagner", "Magdalena Skipper", "Clive Crook", "John Bates"]:
    CAMP[v] = "neutral"
for v in ["Abatzoglou & Williams", "Andrew Dessler", "Andrew Gettelman", "Andrew Lacis", "Andy Skuce", "Ben Booth", "Benjamin Santer", "Berkeley Earth", "Bjorn Stevens", "CERN CLOUD experiment", "Carl Mears", "Chen, Chen & Mu", "Chris Colose", "Clarke & Otto", "Dana Royer", "Daniel Feldman", "David Kirtley", "David Thompson", "Dennis Hartmann", "Eugene Wahl & Caspar Ammann", "Frédéric Parrenin", "Gabriele Hegerl", "Gavin Schmidt", "George Monbiot", "Hugh Willoughby", "IPCC", "Jai Chowdhry Beeman", "James Hansen", "Jeff Severinghaus", "Jeffrey Kiehl", "Jennifer Marlon", "Jeremy Shakun", "John Cook", "John Fyfe", "John Harries", "Joshua Halpern", "Ken Rice", "Kevin Trenberth", "Kretzschmar et al.", "Li, Chen, Yan & Zhang", "Mark Lynas", "Mark Richardson", "Martin Stolpe", "Martin Wild", "Matthew W. Jones", "Michael Mann", "Mike Lockwood", "Myles Allen", "NASA", "National Academies", "National Research Council", "Nicolas Bellouin", "PAGES 2k Consortium", "Patrick Brown", "Paulo Ceppi", "Peter Köhler", "Qiang Fu", "Ralph Keeling", "Rasmus Benestad", "Raymond Pierrehumbert", "Richard Muller", "Richardson & Benestad", "Rong Zhang", "Royal Society", "Shiv Priyam Raghuraman", "Spencer Weart", "Stefan Rahmstorf", "Steven Sherwood", "Terry Gerlach", "Theodosios Chatzistergos", "Thomas Karl", "Thomas Peterson", "Thorsten Mauritsen", "Timothy Andrews", "Vince Cooper & Kyle Armour", "William Connolley & Gavin Schmidt", "World Meteorological Organization", "World Weather Attribution", "Zeke Hausfather", "NOAA", "Met Office", "U.S. Global Change Research Program", "Hamish Gordon", "Rasmus Benestad"]:
    CAMP[v] = "mainstream"

# ---- Later replies and checks (Dec 2026) ----------------------------------------------------
# Added while writing each subdebate's Conclusion box (below): a later reply by the same
# people, an independent check, or a gap a side admits, each with its page and exact
# words (checked 2026-12-07). They hang only in these three debates, not the combined case.
N = []
IPCC_CH5 = "https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-5/"
IPCC_CH7_PDF = "https://www.ipcc.ch/report/ar6/wg1/downloads/report/IPCC_AR6_WGI_Chapter07.pdf"
# A. Cook's 97%
C("cons_tol_rule", "cons", "Richard Tol",
  "The 97% counts papers that give people any part in climate change, not only those saying people are the main cause, and it says nothing about danger.",
  "DEFINITIONAL", "https://richardtol.blogspot.com/2015/03/now-almost-two-years-old-john-cooks-97.html",
  "The alleged consensus is about any human role in climate change, rather than a dominant role, and it is about climate change rather than the dangers it might pose.",
  "Tol on his blog, 25 March 2015; a blog post. This is a point about what is being counted. He does not doubt "
  "the agreement itself: in June 2014 he wrote, 'There is widespread agreement, though, that climate change is "
  "real and human-made.'")
C("cons_myers", "cons_cook16_tol", "Myers, Doran et al.",
  "A new survey of all the earth scientists who answered, not a chosen few, found 91% to 100% agreement that people are warming the planet, higher among those who publish most on climate.",
  "EVIDENTIAL", "https://repository.lsu.edu/geo_pubs/2167",
  "We find that agreement on anthropogenic global warming is high (91% to 100%) and generally increases with expertise.",
  "Krista Myers, Peter Doran and co-authors, 'Consensus revisited', a peer-reviewed paper in Environmental Research "
  "Letters, October 2021 (abstract, Louisiana State University's library). 'Anthropogenic' means caused by people. "
  "John Cook is one of the authors, so it is not an outside check.")
C("cons_myers_most", "cons_tol_rule", "Myers, Doran et al.",
  "Asked directly whether the warming is mostly caused by people, 98.7% of 153 confirmed climate experts said yes.",
  "EVIDENTIAL", "https://repository.lsu.edu/geo_pubs/2167",
  "Out of a group of 153 independently confirmed climate experts, 98.7% of those scientists indicated that the Earth is getting warmer mostly because of human activity such as burning fossil fuels.",
  "The same 2021 paper, which asked about the main cause, the stricter rule Tol and Legates use. No reply from Tol was found.")
# A. CO2 rose after temperature
S("lag_ipcc", "lag_sev", "IPCC",
  "Worldwide, CO2 rose a few centuries before the average temperature at the end of the last ice age, which backs CO2 as an amplifier of warming started by changes in the Earth's orbit.",
  "EVIDENTIAL", IPCC_CH5,
  "Atmospheric CO2 led reconstructed global average temperature by several centuries (Shakun et al., 2012), corroborating the importance of CO2 as an amplifier of orbitally driven warming.",
  "The IPCC's 2021 report (Working Group I, chapter 5, on the end of the last ice age). 'Orbitally driven' means "
  "started by slow changes in the Earth's path around the Sun. No reply from Clark was found.")
# A. The CO2 rise is mostly natural
S("co2_gpc_review", "co2_kohler", "Grosjean, Guiot & Yu",
  "Three more experts the journal asked to check the dispute all backed Köhler's main concerns about Harde's paper.",
  "EVIDENTIAL", "https://retractionwatch.com/2018/04/23/flawed-climate-science-paper-exposed-potential-weaknesses-in-peer-review-process/",
  "According to the editorial, the journal asked three additional experts to review Köhler’s critical commentary; all three “supported the fundamental concerns raised,” noting that the 2017 paper “contains many mistakes, misconceptions and omissions and ignores a vast body of scholarly literature on the subject.”",
  "Martin Grosjean, Joël Guiot and Zicheng Yu, the editors of Global and Planetary Change, in an editorial reported "
  "by Retraction Watch, 23 April 2018. The journal did not withdraw the paper; Retraction Watch reports that Harde "
  "stands by his analysis.")
S("co2_engelbeen", "co2_kohler", "Ferdinand Engelbeen",
  "One molecule is swapped out in a few years, but the extra amount of CO2 takes much longer to fade: half of it is gone in about 35 years.",
  "AGREES", "https://www.ferdinand-engelbeen.be/klimaat/co2_origin.html",
  "The half life time of this extra CO2 (as mass) is much longer than the half life time of an individual CO2 molecule: around 35 years [14].",
  "Ferdinand Engelbeen, a Belgian climate skeptic who writes about where the extra CO2 comes from, on his own page "
  "on the origin of the CO2 rise (last updated October 2022). He makes Köhler's distinction from the skeptic side.")
C("co2_ipcc", "co2_harde19", "IPCC",
  "The world's climate assessment finds the rise in CO2 and other heat-trapping gases since about 1750 is caused by people, beyond doubt.",
  "EVIDENTIAL", "https://www.ipcc.ch/report/ar6/wg1/downloads/report/IPCC_AR6_WGI_SPM.pdf",
  "Observed increases in well-mixed greenhouse gas (GHG) concentrations since around 1750 are unequivocally caused by human activities.",
  "The IPCC's 2021 report, Summary for Policymakers (statement A.1.1); 'unequivocally' means beyond doubt. No reply "
  "from Harde to the carbon fingerprint evidence was found.")
# A. CO2's absorption is saturated
S("sat_wh", "sat_pierre", "van Wijngaarden & Happer",
  "Happer's own calculation puts the extra heat-trapping from more CO2 close to the values published before, not 80 times less.",
  "AGREES", "https://arxiv.org/abs/2006.03098",
  "These forcing results are close to previously published values even though the calculations did not utilize either a CO2 or H2O continuum.",
  "Will van Wijngaarden and William Happer, physicists (Happer a leading skeptic of high warming estimates), in a "
  "2020 preprint on arXiv. How much warming that brings is a separate question (climate sensitivity).")
# A. Water vapour, not CO2
SPENCER14 = "https://www.drroyspencer.com/2014/09/water-vapor-feedback-and-the-global-warming-pause/"
C("wv_spencer14", "wv_ball", "Roy Spencer",
  "Warmer surfaces put more water into the air by evaporation, so the amount of water vapour follows the temperature.",
  "INFERENTIAL", SPENCER14,
  "Increasing surface temperatures cause more evaporation which by itself increases the water vapor content of the atmosphere.",
  "Roy Spencer on his own blog, 'Water Vapor Feedback and the Global Warming Pause', 10 September 2014; a blog post. "
  "A skeptic of high warming estimates himself, he says water vapour rises with temperature, as Lacis does.")
C("wv_spencer_precip", "wv_lacis11", "Roy Spencer",
  "Models can match how much water vapour there is high up, but nobody yet knows how rain-making changes as it warms, so that part is missing from them.",
  "INFERENTIAL", SPENCER14,
  "While climate models can be tuned to produce the average amount of water vapor in the upper troposphere reasonably realistically, we do not understand how precipitation efficiency changes with warming, and so the physics cannot currently be included in climate models for the purpose of predicting climate change.",
  "The same post, 10 September 2014. The upper troposphere is the air several miles up; 'precipitation efficiency' "
  "is how much of the water that rises comes back down as rain.")
C("wv_ar6", "wv_spencer_precip", "IPCC",
  "The extra water vapour that warming brings has been seen by satellites, and climate models match it within the margins of error.",
  "EVIDENTIAL", IPCC_CH7_PDF,
  "Atmospheric moistening has been detected in satellite records (Section 2.3.1.3.3), it is simulated by climate models (Section 3.3.2.2), and the estimates agree within model and observational uncertainty (Soden et al., 2005; Dessler, 2013; Gordon et al., 2013; Chung et al., 2014).",
  "The IPCC's 2021 report (Working Group I, chapter 7, section 7.4.2.2). It does not name Spencer. No later reply "
  "from Spencer was found.")
# A. Volcanoes
EOS = "https://eos.org/articles/human-activity-outpaces-volcanoes-asteroids-in-releasing-deep-carbon"
C("vol_dco", "vol_plimer_sub", "Deep Carbon Observatory",
  "A later worldwide count that takes in the ridges on the sea floor finds that all volcanic places together give off about 280 to 360 million tonnes of CO2 a year.",
  "EVIDENTIAL", EOS,
  "Volcanic regions—including fractures, faults, soil, lakes, mid-ocean ridges, and active vents—outgas 280–360 million metric tons of CO2 per year through direct venting and diffuse emissions.",
  "The Deep Carbon Observatory, a ten-year international research programme on the Earth's carbon, in its 2019 "
  "summing-up, as reported by Eos, the American Geophysical Union's news magazine, 1 October 2019. Mid-ocean ridges "
  "are the long chains of undersea volcanoes. No reply from Plimer was found.")
S("vol_dco_ratio", "vol_dco", "Deep Carbon Observatory",
  "People put out about 40 to 100 times as much CO2 each year as all volcanoes together.",
  "EVIDENTIAL", EOS,
  "The research estimates that human activity annually releases into the atmosphere around 40 to 100 times as much carbon dioxide as does all volcanic activity.",
  "The same Eos report, 1 October 2019.")
# A. 1940-70 cooled while CO2 rose
S("aer_doe_albedo", "aer_wild", "DOE Climate Working Group",
  "A skeptic report agrees that rising air pollution made the Earth reflect more sunlight from the 1950s into the 1980s.",
  "AGREES", DOE_REPORT,
  "Looking back prior to 2000 with less adequate data, Goessling et al. (2025) assessed that the planetary albedo was relatively low around the 1940’s and 50’s before rising industrial aerosol precursor emissions increased the albedo until the 1980’s.",
  "The report for the U.S. Energy Department by five scientists critical of mainstream climate findings (Christy, "
  "Curry, Koonin, McKitrick, Spencer), July 2025; a government report, not peer-reviewed. Albedo is how much "
  "sunlight the Earth reflects; aerosols are the fine particles of air pollution.")
C("aer_ar6_erf", "aer_lindzen", "IPCC",
  "The size of the cooling from air pollution is now known better than before, as lab work, models and measurements have improved.",
  "EVIDENTIAL", IPCC_CH7_PDF,
  "There has been an increase in the estimated magnitude but a reduction in the uncertainty of the total aerosol ERF relative to AR5, supported by a combination of increased process-understanding and progress in modelling and observational analyses.",
  "The IPCC's 2021 report (Working Group I, chapter 7, executive summary); ERF is the push on the climate, here "
  "from air pollution, and AR5 its 2013 report. Its estimate grew, and its range narrowed. No reply from Lindzen "
  "was found.")
# A. An ice age at ten times today's CO2
C("pc_judd", "pc_moore", "Judd et al.",
  "A new temperature record of the last 485 million years finds CO2 was the main control on the Earth's climate across the whole span.",
  "EVIDENTIAL", "https://par.nsf.gov/servlets/purl/10587582",
  "There is a strong correlation between atmospheric carbon dioxide (CO2) concentrations and GMST, identifying CO2 as the dominant control on variations in Phanerozoic global climate and suggesting an apparent Earth system sensitivity of ~8°C.",
  "Emily Judd, Jessica Tierney and co-authors, a peer-reviewed paper in Science, September 2024 (the accepted copy "
  "in the U.S. National Science Foundation's library). GMST is the world's average surface temperature; the "
  "Phanerozoic is the last 540 million years or so. On the ice age itself it says a huge southern continent let ice "
  "sheets grow. No reply from Moore was found.")
S("pc_zhang", "pc_royer06", "Zhang & Fan",
  "Estimates of CO2 around that ice age disagree a lot, because the clues to CO2 get less certain the further back in time you go.",
  "EVIDENTIAL", "https://meetingorganizer.copernicus.org/EGU26/EGU26-16908.html",
  "However, the results of these reconstructions exhibit considerable discrepancies, primarily due to the increasing uncertainty of proxy data with geological age and the difficulty of constraining boundary conditions required by models in deep time.",
  "A conference abstract at the European Geosciences Union meeting, May 2026, on CO2 at the time of the Late "
  "Ordovician ice age; an abstract, not a peer-reviewed paper. Proxy data are natural clues, such as chemistry "
  "locked in old rocks.")
# C. Hot extremes (not challenged here). Pielke's agreement hangs here, not under the IPCC's
# every-region claim: he accepts heat and cold only, and an agreement there would mark the
# whole claim as held by both sides.
PIELKE_WHAT = "https://rogerpielkejr.substack.com/p/what-the-ipcc-actually-says-about"
S("ext_heat_pielke", "ext_heat", "Roger Pielke Jr.",
  "A skeptic agrees the IPCC finds the signal of climate change has already shown up in extreme heat and cold spells.",
  "AGREES", PIELKE_WHAT,
  "The IPCC concludes that, to date, the signal of climate change has emerged in extreme heat and cold spells.",
  "Roger Pielke Jr. in 'What the IPCC Actually Says About Extreme Weather', The Honest Broker, 19 July 2023. He "
  "accepts it for heat and cold, not for the other extremes, which are argued in the other parts of this debate.")
S("ext_heat_doe", "ext_heat", "DOE Climate Working Group",
  "A skeptic report agrees hot days in the U.S. have increased since the 1950s, though it says there are still fewer than in the 1920s and 1930s.",
  "AGREES", DOE_REPORT,
  "While there has been an increase in hot days in the U.S. since the 1950s, a point emphasized by AR6, numbers are still low relative to the 1920s and 1930s.",
  "The report for the U.S. Energy Department by five scientists critical of mainstream climate findings, July 2025; "
  "AR6 is the IPCC's 2021 report.")
# C. The DOE report: no U.S. trends
EMANUEL = "https://www.realclimate.org/images//Critique-of-Chapter-6_Extreme_Weather.pdf"
C("doe_emanuel_wall", "doe", "Kerry Emanuel",
  "Not finding a trend doesn't show there is none: spotting a real change in once-in-50-years storms takes about 500 years of records, and we don't have them.",
  "INFERENTIAL", EMANUEL,
  "In a nutshell, the problem is that robust detection of even once-in-50-year events requires about 500 years of data, which we do not begin to have.",
  "Kerry Emanuel, a hurricane scientist at MIT, in his critique of the report's extreme-weather chapter, August 2025, "
  "posted on RealClimate; a critique, not a peer-reviewed paper. The skeptic side says the same of hurricanes (Curry, "
  "above). No reply from the report's authors was found; they say a court case stops them publishing one.")
# C. Tropical cyclones
S("ext_tc_emanuel_freq", "ext_tc_ipcc", "Kerry Emanuel",
  "No solid finding shows hurricanes are getting more frequent, or expected to.",
  "EVIDENTIAL", EMANUEL,
  "There is no robust scientific finding that hurricane frequency is increasing or expected to increase.",
  "Kerry Emanuel's critique of the DOE report's extreme-weather chapter, August 2025. On how often hurricanes "
  "come he and Pielke agree; his claim against Pielke, below, is about how strong and wet they are.")
C("ext_tc_emanuel", "ext_tc", "Kerry Emanuel",
  "Theory, models and measurements all show at least three changes in hurricane dangers from warming, such as more rain and faster strengthening.",
  "EVIDENTIAL", EMANUEL,
  "There are at least three climate change-induced trends in hurricane-related hazards that were predicted theoretically, simulated by models, and confirmed by observations:",
  "The same critique, August 2025. The three he lists are more rain, a bigger share of the strongest storms, and "
  "faster strengthening. No reply from Pielke to it was found.")
S("ext_tc_major", "ext_tc_emanuel", "Kerry Emanuel",
  "A growing share of hurricanes reach the strongest levels.",
  "EVIDENTIAL", EMANUEL,
  "The proportion of hurricanes that reach high intensity is increasing.",
  "The second of the three changes in Emanuel's critique of the DOE report, August 2025.")
S("ext_tc_major_doe", "ext_tc_major", "DOE Climate Working Group",
  "A skeptic report agrees: since 1980 the share of hurricanes that become major ones has grown.",
  "AGREES", DOE_REPORT,
  "These two trends combine to create an overall increase in the proportion of major hurricanes.",
  "The report for the U.S. Energy Department by five scientists critical of mainstream climate findings, July 2025, "
  "the report Emanuel was answering. It gets there from satellite counts since 1980: 'a weak decrease in the "
  "number of hurricanes, and a slight but insignificant increase in the number of major hurricanes'. Major "
  "hurricanes are Category 3 and up. It does not say what caused the change.")
S("ext_tc_ri", "ext_tc_emanuel", "Kerry Emanuel",
  "Hurricanes are strengthening faster than they used to.",
  "EVIDENTIAL", EMANUEL,
  "Hurricanes are intensifying more rapidly.",
  "The third of the three changes in Emanuel's critique, August 2025. No reply on this from Pielke or the DOE "
  "report's authors was found; searched: Pielke's newsletter The Honest Broker and the DOE report, which does not "
  "take up how fast storms strengthen.")
S("ext_tc_doe_rain", "ext_tc", "DOE Climate Working Group",
  "Warming should bring more hurricane rain, but too few hurricanes come ashore, each in a different place, for the change to be detected.",
  "INFERENTIAL", DOE_REPORT,
  "However, the relatively small number of hurricanes with varying landfall locations and the complex dynamics associated with each storm preclude meaningful detection of change.",
  "The report for the U.S. Energy Department, July 2025. Just before, it says: 'Process-based understanding also "
  "suggests that storm surges and rainfall from hurricanes should be increasing with warmer temperatures.'")
C("ext_tc_rain", "ext_tc_doe_rain", "Kerry Emanuel",
  "More hurricane rain, and so more flooding, is already being seen.",
  "EVIDENTIAL", EMANUEL,
  "Hurricanes are producing more rain, causing increased flooding.",
  "The first of the three changes in Emanuel's critique of that report, August 2025, which he calls 'predicted "
  "theoretically, simulated by models, and confirmed by observations'. No reply from the report's authors was "
  "found; they say a court case stops them publishing one.")
# C. Disaster losses
C("ext_loss_botzen", "ext_loss", "Botzen, Estrada & Tol",
  "The usual way of adjusting losses for growth assumes damage rises exactly in step with wealth, and that assumption is flawed.",
  "INFERENTIAL", "https://dspace.library.uu.nl/handle/1874/412646",
  "Flaws exist in commonly used normalisation approaches that assume unitary elasticities between exposure indicators and losses.",
  "Wouter Botzen, Francisco Estrada and Richard Tol, economists, a peer-reviewed comment on Pielke's paper in "
  "Environmental Hazards, 2021 (abstract, Utrecht University's library). 'Normalisation' is the adjustment for "
  "growth in people and wealth. No reply from Pielke was found.")
C("ext_loss_muller", "ext_loss_will", "Muller, Klotzbach, Bowen et al.",
  "U.S. hurricane damage was recorded differently over the years, so a 2025 team chose to draw no trend lines through it at all.",
  "EVIDENTIAL", "https://par.nsf.gov/servlets/purl/10611828",
  "It is important that users of this dataset be aware of the uncertainty through time, and for this reason, authors refrain from trendline analysis in this study.",
  "A peer-reviewed paper on a U.S. hurricane damage dataset, January 2025 (the accepted copy in the U.S. National "
  "Science Foundation's library); Philip Klotzbach, one of its authors, has written with Pielke.")
# C. Fire weather
SOW = "https://essd.copernicus.org/articles/18/8037/2026/"
C("wf_sow26", "wf_doe", "State of Wildfires team",
  "More and more studies find human-caused warming makes extreme fire weather more likely and the biggest burns bigger.",
  "EVIDENTIAL", SOW,
  "An increasing body of evidence shows that extreme fire weather is more likely with anthropogenic climate forcing (Abatzoglou et al., 2025; Turco et al., 2026b; Jones et al., 2022; Jones et al., 2024b), with the extent of extreme BA also amplified (Kelley et al., 2025).",
  "'State of Wildfires 2025-2026', the yearly peer-reviewed report by a large international team, in Earth System "
  "Science Data, 11 November 2026. BA is burned area; 'anthropogenic' means caused by people.")
# C. The world burns less
C("wf_sow_limited", "wf_lomborg26", "State of Wildfires team",
  "The total area burned, on its own, tells little about how fires are changing from region to region.",
  "INFERENTIAL", SOW,
  "However, BA alone provides only a limited understanding of the observed changes in spatially heterogeneous and highly complex contemporary fire regimes, with compound drivers and impacts on both local and global scales.",
  "The 'State of Wildfires 2025-2026' report, 11 November 2026, which also accepts the global fall in burned area. "
  "No reply from Lomborg was found.")
# B. IPCC: about all of the warming is human
AR6_CH3_PDF = "https://www.ipcc.ch/report/ar6/wg1/downloads/report/IPCC_AR6_WGI_Chapter03.pdf"
GILLETT = "https://doi.org/10.22541/essoar.175745244.41950365/v2"
C("doe_share", "r_attr", "DOE Climate Working Group",
  "Once a sudden shift in the Pacific in the 1970s is allowed for, 40% or more of the warming in the late 1900s counts as natural.",
  "INFERENTIAL", DOE_REPORT,
  "When the Great Pacific Climate Shift is accounted for in climate attribution analyses since 1950, 40 percent or more of the warming in the second half of the 20th century is attributed to natural internal variability (McLean et al., 2009; Tung and Zhou, 2013; Chylek et al., 2016; Scafetta, 2021).",
  "The report for the U.S. Energy Department by five scientists critical of mainstream climate findings, July 2025; "
  "a government report, not peer-reviewed. 'Natural internal variability' means swings the climate makes on its "
  "own, such as ocean cycles.")
S("ar6_tropaloft", "hsp_mck_amp", "IPCC",
  "The IPCC agrees most models warm the air high over the tropics faster than measured, by at least 0.1°C a decade over 1979-2014.",
  "AGREES", AR6_CH3_PDF,
  "For upper air temperature, there is medium confidence that most CMIP5 and CMIP6 models overestimate observed warming in the upper tropical troposphere by at least 0.1°C per decade over the period 1979 to 2014.",
  "The IPCC's 2021 report (Working Group I, chapter 3, executive summary). CMIP5 and CMIP6 are the two latest sets "
  "of climate models; the upper troposphere is the air several miles up.")
C("fp_gillett", "fp_mck_allen", "Nathan Gillett",
  "The IPCC's figure for human warming rested on three methods, and one of them used a plain ordinary regression, not the disputed step.",
  "EVIDENTIAL", GILLETT,
  "Haustein et al. (2017) used a simple Ordinary Least Squares regression, and output from an energy balance model.",
  "Nathan Gillett, a climate scientist at Environment and Climate Change Canada, in the 'Climate Experts' Review of "
  "the DOE Climate Working Group Report' edited by Andrew Dessler and Robert Kopp, September 2025 (a preprint on "
  "ESS Open Archive). No reply from McKitrick was found.")
# B. IPCC: about 3°C for doubled CO2
S("ecs_lewis_cloud", "cf_doe_cloud", "Nic Lewis",
  "How clouds respond to warming is still poorly pinned down, and it is the biggest source of uncertainty in the physics-based estimates.",
  "INFERENTIAL", "https://acp.copernicus.org/articles/25/8821/2025/acp-25-8821-2025.html",
  "Cloud feedback remains quite poorly constrained and is the dominant source of process evidence feedback uncertainty.",
  "Nic Lewis, an independent researcher who finds lower sensitivity, in a peer-reviewed comment in Atmospheric "
  "Chemistry and Physics, August 2025. 'Process evidence' means estimates built from the physics of clouds, water "
  "vapour and so on.")
S("ecs_tam", "ecs_andrews", "Tam et al.",
  "Models disagree so much about how the warming pattern changes the answer that past warming can't set an upper limit on future warming.",
  "EVIDENTIAL", "https://acp.copernicus.org/articles/26/4289/2026/acp-26-4289-2026.html",
  "Climate models exhibit large uncertainty in the magnitude of the pattern effect – an uncertainty so large that it precludes observational estimates on the upper bound of future warming (Sherwood et al., 2020; Armour et al., 2024).",
  "Tam, Myers, Zelinka, Proistosescu, Lin and Marvel, a peer-reviewed paper in Atmospheric Chemistry and Physics, "
  "March 2026. The 'pattern effect' is how the uneven warming of the sea surface, above all in the tropical "
  "Pacific, changes how much the world warms.")
# B. The thermometer record
C("rec_mcintyre12", "rec_watts12", "Steve McIntyre",
  "A co-author of the 2012 paper said it left out changes in the time of day readings were taken, which must be corrected for.",
  "INFERENTIAL", "https://climateaudit.org/2012/07/31/surface-stations/",
  "There is a confounding interaction with TOBS that needs to be allowed for, as has been quickly and correctly pointed out.",
  "Steve McIntyre, a skeptic and one of the paper's authors, on his blog Climate Audit, 31 July 2012, two days "
  "after it was announced; TOBS is the time of observation, the time of day a reading was taken.")
C("rec_crn_wall", "rec_watts15", "Zeke Hausfather",
  "The top-quality reference stations only began in 2004, so they can check the corrections directly only for recent years.",
  "INFERENTIAL", "https://judithcurry.com/2016/02/09/assessing-u-s-temperature-adjustments-using-the-climate-reference-network/",
  "The Climate Reference Network was only established in 2004, so we can only directly test the adjustments for the recent period.",
  "Zeke Hausfather in a guest post on Judith Curry's blog Climate Etc., 9 February 2016, comparing the corrected "
  "U.S. record with NOAA's Climate Reference Network, a set of stations built in ideal spots. He finds they match "
  "since 2004. No reply from Watts was found, and his 2015 study has not appeared in a journal.")
# B. The hockey stick
S("hs_nrc_wall", "hs_nrc", "National Research Council",
  "The panel trusted reconstructions less before 1600, and much less before 900, mainly because few well-dated records exist.",
  "EVIDENTIAL", "https://web.archive.org/web/20211207155632/https://www.nap.edu/read/11676/chapter/2",
  "The main reason that our confidence in large-scale surface temperature reconstructions is lower before A.D. 1600 and especially before A.D. 900 is the relative scarcity of precisely dated proxy evidence.",
  "The same 2006 report's summary (archived copy). Proxy evidence means natural records such as tree rings, corals "
  "and lake mud.")
C("hs_mcintyre21", "hs_pages", "Steve McIntyre",
  "In the band from the equator to 30° north, so few long records exist that today's warmth and that of the first thousand years can't be ranked, either way.",
  "INFERENTIAL", "https://climateaudit.org/2021/09/15/pages-2019-0-30n-proxies/",
  "All one can say for sure is that, based on the PAGES2019 0-30N proxy network, it’s impossible to assert that modern temperatures in this latband exceed first millennium values (or vice versa.)",
  "Steve McIntyre on Climate Audit, 15 September 2021; a blog post. He says the records cannot settle it either way.")
C("hs_ar6faq", "hs_hamlin", "IPCC",
  "Over the past 2,000 years some regions warmed while others cooled at the same time.",
  "EVIDENTIAL", "https://www.ipcc.ch/report/ar6/wg1/downloads/report/IPCC_AR6_WGI_Chapter02.pdf",
  "During decades and centuries of the past 2000 years, some regions warmed more than the global average while, at the same time, other regions cooled.",
  "The IPCC's 2021 report (Working Group I, chapter 2, Frequently Asked Question 2.1). No reply from Hamlin was "
  "found.")
# B. The pause
AR6_CH3 = "https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-3/"
C("pz_ar6", "pz", "IPCC",
  "Warming did slow for a while after 1998, but the slower stretch was only for a time, and strong warming followed it.",
  "EVIDENTIAL", AR6_CH3,
  "The slower rate of GMST increase observed over 1998–2012 compared to 1951–2012 was a temporary event followed by a strong GMST increase (very high confidence).",
  "The IPCC's 2021 report (Working Group I, chapter 3, Cross-Chapter Box 3.1); GMST is the world's average surface "
  "temperature. It grants the slowdown was real, as Fyfe says below, and says it did not last.")
C("pz_ar6_data", "pz_ipcc", "IPCC",
  "Better temperature records, made since, show more warming over 1998-2012 than the earlier records did.",
  "EVIDENTIAL", AR6_CH3,
  "Improved observational datasets since AR5 show a larger GMST trend over 1998–2012 than earlier estimates.",
  "The same box of the IPCC's 2021 report, answering its own 2013 report (AR5).")
C("pz_uah", "pz", "Roy Spencer",
  "In the satellite record of the lower air, run by skeptics, 2024 was by far the warmest of 46 years, about 0.77°C above the 30-year average.",
  "EVIDENTIAL", "https://www.drroyspencer.com/2025/01/uah-v6-1-global-temperature-update-for-december-2024-0-62-deg-c/",
  "As seen in the following ranking of the years from warmest to coolest, 2024 was by far the warmest in the 46-year satellite record averaging 0.77 deg. C above the 30-year mean, while the 2nd warmest year (2023) was +0.43 deg. C above the 30-year mean.",
  "Roy Spencer, a skeptic of high warming estimates who runs the University of Alabama in Huntsville satellite "
  "temperature record with John Christy, in his monthly update on his blog, 3 January 2025; a blog post. The record "
  "measures the lowest few miles of the air, not the surface. The same post gives its warming since January 1979 "
  "as 0.15°C a decade.")
# B. Ocean cycles
C("nat_ar6wall", "nat_mann20", "IPCC",
  "How much people shaped the Atlantic and Pacific swings can't yet be pinned down: the records are short, the models are imperfect and the causes are poorly understood.",
  "EVIDENTIAL", AR6_CH3_PDF,
  "Uncertainties remain in quantification of the human influence on AMV and PDV due to brevity of the observational records, limited model performance in reproducing related sea surface temperature (SST) anomalies despite improvements from CMIP5 to CMIP6 (medium confidence), and limited process understanding of their key drivers.",
  "The IPCC's 2021 report (Working Group I, chapter 3, executive summary). AMV and PDV are the slow swings of the "
  "Atlantic and Pacific. It is less sure than either Tung or Mann.")
C("nat_gillett", "nat_doe", "Nathan Gillett",
  "Averaging is used only to find the part caused by outside pushes; the natural swings are measured from the real data that's left over.",
  "EVIDENTIAL", GILLETT,
  "While ensemble means are indeed used to estimate the forced response from climate model simulations in standard optimal fingerprinting, internal variability is estimated directly from observations, as a residual from the regression against simulated forced responses.",
  "Nathan Gillett in the 'Climate Experts' Review of the DOE Climate Working Group Report', September 2025. No "
  "reply from the report's authors was found; they say a court case stops them publishing one.")
LATER = list(N)
BASE += LATER
for v, c in [("Myers, Doran et al.", "mainstream"), ("Grosjean, Guiot & Yu", "neutral"),
             ("Ferdinand Engelbeen", "skeptic"), ("van Wijngaarden & Happer", "skeptic"),
             ("Deep Carbon Observatory", "mainstream"), ("Judd et al.", "mainstream"), ("Zhang & Fan", "mainstream"),
             ("Kerry Emanuel", "mainstream"), ("Botzen, Estrada & Tol", "neutral"),
             ("Muller, Klotzbach, Bowen et al.", "neutral"), ("State of Wildfires team", "mainstream"),
             ("Nathan Gillett", "mainstream"), ("Tam et al.", "mainstream")]:
    CAMP[v] = c

# ---- Conclusions (debate.Claim.conclusion), one per subdebate; see conclusions.py ---------
from conclusions import check as check_conclusion
CONCLUSION = {
 # A
 "cons":
  "They agree: most climate research accepts that people are warming the planet; Tol, the survey's best-known "
  "critic, wrote that this agreement is widespread.\n"
  "They still disagree: whether Cook's own rating was done soundly; no reply to Tol's 2016 doubts was found. Other "
  "teams' counts came out close to his: 91-100% of earth scientists, and over 99% of 88,125 papers.\n"
  "It comes down to (a question of what to count): papers giving people any part, 97% (Cook); experts asked about "
  "the main cause, 98.7% of 153 (Myers, with Cook); only papers stating a human share over half, 0.3% (Legates), a "
  "rule Skuce calls absurd.",
 "lag":
  "They agree: as the last ice age ended, the warming let CO2 out of the ocean, and CO2 went up too.\n"
  "They still disagree: Clark says CO2 following temperature means it can't cause warming. Schmidt and "
  "Severinghaus say the CO2 then made the warming bigger.\n"
  "It comes down to (on the record): the ice-core measurements. Better-dated Antarctic cores show CO2 and "
  "temperature rising together, with temperature ahead by about 500 years only at the turns; 80 records worldwide "
  "show temperature rising after CO2 (Shakun).",
 "co2_harde":
  "They agree: a single CO2 molecule stays in the air only a few years before it is swapped for another.\n"
  "They still disagree: Harde says that means most of the rise is natural. Köhler says swapping molecules is not "
  "removing CO2, so the extra amount lasts far longer.\n"
  "It comes down to (on the record): Engelbeen, a skeptic, also says the extra CO2 lasts decades; the journal's "
  "three extra reviewers backed Köhler; and the UN climate panel says people caused the rise.",
 "sat":
  "They agree: CO2's main heat-trapping band is nearly full, so each extra bit of CO2 adds less than the last.\n"
  "They still disagree: Hug said doubling CO2 would trap about 80 times less extra heat than the IPCC says. "
  "Pierrehumbert says the edges of the band, and the thin air high up, still take in more.\n"
  "It comes down to (on the record): William Happer, from Hug's own side, did the sum himself and got close to the "
  "usual figure; instruments on the ground and in space have seen CO2's extra heat-trapping grow.",
 "wv_ball":
  "They agree: water vapour traps more heat than any other gas, and warmer air holds more of it.\n"
  "They still disagree: Ball says that leaves CO2 a minor player. Lacis says CO2 sets the temperature and water "
  "vapour only follows it, making changes bigger.\n"
  "It comes down to (on the record): Roy Spencer, a skeptic scientist, agrees water vapour follows temperature, and "
  "the UN climate panel's 2021 report says satellites have seen the extra water vapour the models expect.",
 "vol_plimer":
  "They agree: volcanoes on land and under the sea both give off CO2.\n"
  "They still disagree: Plimer says most volcanoes are under the sea and go unmeasured. Gerlach says the undersea "
  "ones are counted, and all volcanoes together give off a small part of what people do.\n"
  "It comes down to (on the record): a later worldwide count in 2019, which took in the volcanoes along the sea "
  "floor, found people put out about 40 to 100 times as much as all volcanoes. Plimer has not replied.",
 "sl_gt":
  "They agree: overall, heat flows from warmer things to cooler ones.\n"
  "They still disagree: Gerlich and Tscheuschner say a cooler sky therefore can't warm the ground. Halpern says "
  "heat goes both ways, and the total still flows from warm to cold.\n"
  "It comes down to (on the record): Roy Spencer, a skeptic scientist, wrote that a cooler object can still make a "
  "warm one warmer, as a blanket does.",
 "aer_ball":
  "They agree: air pollution reflects sunlight and cools; from the 1950s to the 1980s less sunlight reached the "
  "ground.\n"
  "They still disagree: Lindzen says models each pick their own amount of pollution cooling to match the past. "
  "Others say the dimming was measured, and part of the 1940s drop came from a change in how ships took "
  "sea temperatures.\n"
  "It comes down to (on the record): the Energy Department's 2025 skeptic team agrees pollution made the Earth "
  "more reflective then, and the UN climate panel's 2021 report says the size of that cooling is better known now.",
 "pc_moore":
  "They agree: there was an ice age about 450 million years ago, when CO2 was much higher than today.\n"
  "They still disagree: Moore says this undercuts the link between CO2 and warming. Royer says a dimmer Sun let ice "
  "form at higher CO2, and a 2024 record of 485 million years finds CO2 was the main control on climate.\n"
  "It comes down to (a missing measurement): there is no detailed CO2 record for that short ice age; a 2026 study "
  "says estimates disagree because the clues get less certain the further back you go.",
 "gnd_1":
  "They agree: burning fossil fuels puts CO2 into the air, and CO2 traps heat.\n"
  "It comes down to (on the record): skeptic scientists Lindzen, Happer and Koonin, and the Energy Department's "
  "2025 skeptic team, say so in their own words; they dispute only how much warming follows.",
 "gnd_2":
  "They agree: the world has warmed about 1°C since the late 1800s.\n"
  "It comes down to (on the record): skeptics David Whitehouse and the Energy Department's 2025 team say so in "
  "their own words.",
 "gnd_3":
  "They agree: the CO2 in the air is rising mainly because people burn fossil fuels.\n"
  "It comes down to (on the record): Roy Spencer and the Energy Department's 2025 skeptic team, both skeptics, say "
  "so in their own words.",
 "gnd_4":
  "They agree: people caused about half or more of the warming since about 1950.\n"
  "They still disagree: the U.S. climate assessment says people are the main cause; Judith Curry, a skeptic, puts "
  "it at about half.\n"
  "It comes down to (on the record): Curry's own best guess, about half, is the low end of the assessment's range.",
 "gnd_5":
  "They agree: extreme heat is becoming more common and more intense.\n"
  "It comes down to (on the record): Bjorn Lomborg, a skeptic, wrote that global warming clearly makes heat waves "
  "worse.",
 # C
 "r_ext":
  "They agree: the signal of climate change has clearly shown up in heat and cold spells.\n"
  "They still disagree: whether the evidence for heavy rain, droughts and hurricanes is as strong; those are argued "
  "in the other parts of this debate.\n"
  "It comes down to (on the record): for heat, skeptics agree in their own words (Pielke and the Energy "
  "Department's 2025 team, under the heat part); the rest stays with the other parts.",
 "ext_heat":
  "They agree: hot extremes have become more common since the 1950s.\n"
  "They still disagree: the skeptic report adds that U.S. hot days are still fewer than in the 1920s and 1930s.\n"
  "It comes down to (on the record): the Energy Department's 2025 skeptic team and Roger Pielke Jr. both accept the "
  "rise in heat in their own words.",
 "doe":
  "They agree: U.S. hot days have risen since the 1950s, and no solid finding shows hurricanes getting more "
  "frequent.\n"
  "They still disagree: the report reads 'no trend found' as no change; the National Academies find trends in heat "
  "and heavy rain.\n"
  "It comes down to (a missing measurement): the records are too short. Curry says so of hurricanes, and Emanuel "
  "says spotting a change in once-in-50-years storms needs about 500 years of data.",
 "ext_tc":
  "They agree: no solid finding shows hurricanes getting more frequent, and the share reaching the strongest "
  "levels has grown since 1980; the Energy Department's 2025 skeptic team says both.\n"
  "They still disagree: on rain, the skeptic team says warming should bring more but too few hurricanes come ashore "
  "to detect it; Emanuel says it is already seen. On faster strengthening, no reply from Pielke or the team was "
  "found.\n"
  "It comes down to (a missing measurement): whether the short record of storms that come ashore can show the rain "
  "change yet. The skeptic team says not, Emanuel says it has; the team says a court case stops it publishing its "
  "replies.",
 "ext_emerge":
  "They agree: in the IPCC's table only heat, and fewer cold spells, have clearly 'emerged'. Rice accepted Pielke's "
  "point on the IPCC's formal wording, and Pielke would reword the skeptic line to 'with high confidence'.\n"
  "They still disagree: whether 'not emerged' means 'not detected'. Dessler and Rice say a change can be detected "
  "and tied to people first; a lead author of that IPCC chapter backed Dessler.\n"
  "It comes down to (a question of what to count): which test. By the IPCC's emergence test, only heat and cold "
  "count; by detecting and tying a trend to people, more do, as Dessler says, though most not 'with high "
  "confidence', as Pielke says.",
 "ext_loss":
  "They agree: losses must be adjusted for growth in people and wealth, and old U.S. damage records were not kept "
  "the same way over time.\n"
  "They still disagree: Pielke finds no climate signal in adjusted losses. Willoughby finds hurricane damage "
  "growing faster than the economy, though on Pielke's data the rise is too small to be sure of.\n"
  "It comes down to (a missing measurement): no damage record has been kept the same way for long enough; a 2025 "
  "team drew no trend lines at all because of it.",
 "wf_ipcc":
  "They agree: the world burns less land this century, while fires are getting fiercer in some regions; the skeptic "
  "report grants the second, and Marlon, for the critics, the first.\n"
  "They still disagree: the IPCC finds people have made fire weather worse in some regions; the skeptic report says "
  "the IPCC has not tied wildfires themselves to people. The IPCC line is about fire weather, not area burned.\n"
  "It comes down to (a question of what to count): fire weather region by region, worse with warming (IPCC, medium "
  "confidence); area burned worldwide, down (satellites); forest area burned, up in places, the U.S. included "
  "(Marlon, Jones).",
 "wf_lomborg20":
  "They agree: the world burns less land than it used to, mostly because of farming and fire control; the 2026 "
  "State of Wildfires report accepts the global fall too.\n"
  "They still disagree: Lomborg says judge climate by the world total. Jones and the State of Wildfires team say "
  "the total, mostly African savannas, hides more burning in some forests.\n"
  "It comes down to (a question of what to count): the world total, down about a quarter in two decades (Jones) or "
  "a third since 1900 (Lomborg); some forests, such as the Pacific U.S. and the far north, up by half or more "
  "(Jones). Lomborg's reply argues the yardstick, not the forest numbers.",
 # B
 "r_attr":
  "They agree: greenhouse gases from people have warmed the planet since the late 1800s.\n"
  "They still disagree: how much. The IPCC, and Muller, a former skeptic who rebuilt the record himself, say about all of it; the Energy Department's 2025 skeptic team says 40% or more of the late-1900s warming came from a natural Pacific shift.\n"
  "It comes down to (a missing measurement): how big the slow natural ocean swings are. The IPCC says the records are too short to pin that down, and Kravtsov, from the skeptic side, finds the models miss the real swings (see the ocean-cycles part).",
 "r_ecs":
  "They agree: doubling CO2 would warm the planet, and the least-known part is how clouds and the tropical Pacific respond; Lewis calls clouds the biggest unknown.\n"
  "They still disagree: Lewis puts it near 2°C, Sherwood and the IPCC near 3°C. Most of that gap is input choices, taken step by step in this site's debate 'How much warming from doubling CO2: nearer 2°C or nearer 3°C?'\n"
  "It comes down to (a missing measurement): the top of the range. A 2026 study by Tam's team says models disagree so much on the warming pattern that past warming can't yet cap how high it could go; Andrews says the recent pattern made estimates come out low.",
 "rec":
  "They agree: many U.S. stations are badly placed, and readings must be corrected for changes such as the time of day they were taken; McIntyre, Watts's co-author, said the 2012 paper missed that.\n"
  "They still disagree: Watts says well-placed stations warm only about two-thirds as much. Checked since 2004 against a new network of ideally placed stations, the corrected record matches it (Hausfather); no reply from Watts was found.\n"
  "It comes down to (a missing measurement): only the years before 2004. The ideal stations did not exist then, so older corrections can't be checked against them directly.",
 "hs":
  "They agree: some regions were about as warm in medieval times as in the late 1900s; and the National Research Council sided with McIntyre that Mann's early method could make a hockey stick out of random noise.\n"
  "They still disagree: whether that warmth came everywhere at once and matched today's. For the last 400 years the Council was highly confident the late 1900s were the warmest; PAGES finds only recent warming hit almost everywhere at once.\n"
  "It comes down to (a missing measurement): before about 1600, and in the tropics, there are too few well-dated natural records like tree rings and corals; the Council and McIntyre each say so.",
 "pz":
  "They agree: in the older records the surface warmed more slowly from about 1998 to 2012; Fyfe, on the mainstream side, says the slowdown was real.\n"
  "They still disagree: Curry asks whether natural swings that caused it also caused much of the warming before it. Others say heat kept building up in the ocean.\n"
  "It comes down to (on the record): the warming did not stay stalled. The satellite record run by Roy Spencer, a skeptic, has 2024 as by far the warmest of 46 years, and the surface records have 2015 to 2024 as the ten warmest.",
 "nat":
  "They agree: the North Atlantic warms and cools over decades, and models don't reproduce those swings well; the IPCC and Kravtsov, from Tung's side, each say so.\n"
  "They still disagree: Tung says a natural ocean cycle caused 40% of the last 50 years' warming. Mann, Booth and Stolpe say pollution and volcanoes drove most of the swings, and natural cycles caused under 10%.\n"
  "It comes down to (a missing measurement): the records are too short to pin down how much of these swings people caused, the IPCC says; Kravtsov's 2025 study, from Tung's side, puts no share on them either.",
}

# ---- Build each debate -----------------------------------------------------------------
parent_of = {n[0]: n[2] for n in BASE}
def topic_of(key):
    k = key
    while k is not None and k != "root":
        if k in PROMOTE:
            return PROMOTE[k][0]
        k = parent_of[k]
    raise AssertionError(f"{key} answers no topic")

debates = {p: [] for p in "ABC"}
for n in BASE:
    key, kind, anchor, voice, text, basis, url, excerpt, desc = n
    if kind == "root":
        continue
    part = topic_of(key)
    if key in PROMOTE:
        side = PROMOTE[key][1]
        n = (key, "support" if side == "S" else "challenge", "root", voice, text, "SUBDEBATE", url, excerpt, desc)
    debates[part].append(n)
# The common ground hangs from A's topic.
for key, kind, anchor, voice, text, basis, url, excerpt, desc in GROUND:
    if anchor == "rootA":
        anchor, basis = "root", "SUBDEBATE"
    else:
        # A skeptic saying the point again in their own words: they hold it too.
        basis = "AGREES"
    debates["A"].append((key, kind, anchor, voice, text, basis, url, excerpt, desc))

# ---- Checks ------------------------------------------------------------------------------
valid_bases = {"", "EVIDENTIAL", "AUTHORITY", "DEFINITIONAL", "NORMATIVE", "INFERENTIAL", "SUBDEBATE", "AGREES"}
all_excerpts = []
for part, claims in debates.items():
    keys = ["root"] + [n[0] for n in claims]
    assert len(keys) == len(set(keys)), ("duplicate keys", part)
    for i, n in enumerate(claims):
        assert n[5] in valid_bases, (n[0], n[5])
        assert (n[5] == "SUBDEBATE") == (n[2] == "root"), ("subdebate link", n[0])
        assert n[2] in keys[:i + 1], ("anchor must come first", n[0], n[2])
        all_excerpts.append(n[7])
assert len(all_excerpts) == len(set(all_excerpts)), "two claims quote the same words"
assert sum(len(c) for c in debates.values()) == len(BASE) - 1 + len(GROUND), "every claim lands once"
def camp(voice):
    return CAMP[voice]
for part, claims in debates.items():
    for n in claims:
        assert n[3] in CAMP, ("voice without a camp", n[3])
SUBDEBATES = {n[0] for claims in debates.values() for n in claims if n[5] == "SUBDEBATE"}
for key, text in CONCLUSION.items():
    assert key in SUBDEBATES, ("a box belongs on a subdebate", key)
    check_conclusion(key, text)
for part, claims in debates.items():
    for n in LATER:
        assert "_" not in n[4] + n[8], ("a key in reader-facing text", n[0])

# ---- Emit ----------------------------------------------------------------------------------
def esc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")

# Descriptions point at other claims by their keys here ("see sat_hague"). A reader
# sees the description, so each key becomes the claim it names, in words.
WHERE = {}
for _part, _claims in debates.items():
    for n in _claims:
        WHERE[n[0]] = (_part, n[3], n[4])
_KEY = re.compile(r"\b(" + "|".join(sorted((re.escape(k) for k in WHERE if "_" in k), key=len, reverse=True)) +
                  r")\b|(?<=see )(" + "|".join(sorted((re.escape(k) for k in WHERE if "_" not in k), key=len, reverse=True)) +
                  r")\b")
def readable(desc, part):
    def name(m):
        p, voice, text = WHERE[m.group(1) or m.group(2)]
        words = text.split()
        short = " ".join(words[:7]).rstrip(",;:.") + ("…" if len(words) > 7 else "")
        where = "" if p == part else f" in the debate “{TOPICS[p][1].rstrip('.')}”"
        return f"{voice}'s claim “{short}”{where}"
    return _KEY.sub(name, desc)
for _part, _claims in debates.items():
    for n in _claims:
        assert not re.search(r"\b[a-z0-9]+_[a-z0-9_]+\b", readable(n[8], _part)), ("a key left in a description", n[0])

for part, claims in debates.items():
    name, topic = TOPICS[part]
    out = os.path.join(HERE, "..", name + ".pbtxt")
    out_sources = os.path.join(HERE, "..", name + ".SOURCES.md")
    lines = []
    def step(*fields):
        lines.append("steps {\n  action {\n    username: \"guest\"")
        for k, v in fields:
            if isinstance(v, int):
                lines.append(f"    {k}: {v}")
            elif v:
                lines.append(f"    {k}: \"{esc(v)}\"")
        lines.append("  }\n}")
    lines.append(f'name: "{name}"\n')
    lines.append(f"# {topic}")
    lines.append("# Part of the climate question, split into three debates on 2026-11-22. Entered by one")
    lines.append("# reader in the voices of the people who said each thing, each with its page and words.")
    lines.append("#")
    lines.append("# Generated by generators/gen_climate_split.py from gen_climate_sourced.py; edit there.\n")
    step(("event_type", "CREATE_USER"))
    step(("event_type", "CREATE_DEBATE"), ("debate_topic", topic))
    step(("event_type", "JOIN_DEBATE"), ("debate_id", 1))
    step(("event_type", "ENTER_DEBATE"), ("debate_id", 1))
    step(("event_type", "GO_TO_CLAIM"), ("claim_id", 1))
    step(("event_type", "SUBMIT_EDIT_CLAIM_DESCRIPTION"), ("claim_description", note(part)))
    ids = {"root": 1}
    next_id = 2
    for key, kind, anchor, voice, text, basis, url, excerpt, desc in claims:
        target = ids[anchor]
        step(("event_type", "GO_TO_CLAIM"), ("claim_id", target))
        if kind == "support":
            step(("event_type", "ADD_CHILD_CLAIM"), ("claim_text", text), ("claim_description", readable(desc, part)),
                 ("voice", voice), ("basis", basis), ("source_url", url), ("source_excerpt", excerpt))
        else:
            step(("event_type", "START_CHALLENGE_CLAIM"))
            step(("event_type", "ADD_CLAIM_TO_BE_CHALLENGED"), ("claim_id", target))
            step(("event_type", "OPEN_ADD_CHALLENGE"))
            step(("event_type", "SUBMIT_CHALLENGE_CLAIM"), ("claim_text", text), ("challenge_description", readable(desc, part)),
                 ("voice", voice), ("basis", basis), ("source_url", url), ("source_excerpt", excerpt))
        ids[key] = next_id
        # Its voice's camp, as stated here: what common ground is computed from.
        step(("event_type", "SET_VOICE_CAMP"), ("claim_id", next_id), ("voice_camp", camp(voice)))
        if source_kind(url):
            step(("event_type", "SET_SOURCE_KIND"), ("claim_id", next_id), ("source_kind", source_kind(url)))
        if key in CONCLUSION:
            step(("event_type", "SET_CONCLUSION"), ("claim_id", next_id), ("conclusion", CONCLUSION[key]))
        next_id += 1
    total = next_id - 1
    lines.append("steps {")
    lines.append(f'  expectations {{ check_type: "COLLECTION_SIZE" expected_count: {total} }}')
    lines.append("}")
    io.open(out, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")

    by_url = {}
    for key, kind, anchor, voice, text, basis, url, excerpt, desc in claims:
        by_url.setdefault(url, []).append((voice, excerpt))
    voices = sorted({n[3] for n in claims if n[3]})
    md = [f"# Sources behind {name}.pbtxt", "", f"Topic: {topic}", "", note(part), "",
          "Every page below was opened and quoted between 2026-10-30 and 2026-11-22. PDFs were read as downloaded "
          "text; paywalled papers through their official abstracts (Crossref, Europe PMC, DOAJ), linked here by DOI.",
          "", "## Voices and their camps", ""]
    for v in voices:
        md.append(f"- {v}: {camp(v)}")
    md += ["", "## Sources", ""]
    for i, (url, uses) in enumerate(by_url.items(), 1):
        md.append(f"{i}. {url}  ")
        md.append(f"   voice: {', '.join(sorted({v for v, _ in uses}))}  ")
        for _, ex in uses:
            md.append(f"   > {ex}")
        md.append("")
    io.open(out_sources, "w", encoding="utf-8", newline="\n").write("\n".join(md))
    subs = [n for n in claims if n[5] == "SUBDEBATE"]
    print(f"{name}: {total} claims, {len(subs)} subdebates "
          f"({sum(1 for n in subs if n[1] == 'support')} for, {sum(1 for n in subs if n[1] == 'challenge')} against), "
          f"{len(voices)} voices")
