# Emits test/scenarios/ClimateCaseSourced.pbtxt and ClimateCaseSourced.SOURCES.md:
# the dispute over whether humans are causing global warming, entered by one
# reader ("guest") in the voices of the people who actually said each thing.
# Every claim carries the page it was taken from and the words on it.
#
# Research: three passes on 2026-10-30, one per pair of strands (the IPCC root,
# the Sun and the ice-core lag; the models and the temperature record; the 2025
# Energy Department report and the consensus counts). Every page was opened;
# PDFs and paywalled journals were read as downloaded text or through their
# official abstracts (Crossref, Europe PMC), and the links point at the DOI.
# Quotes the researchers could not open (Koonin's WSJ op-ed, the AMS statement,
# Legates's "41 of 11,944") are left out.
import io
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "ClimateCaseSourced.pbtxt")
OUT_SOURCES = os.path.join(HERE, "..", "ClimateCaseSourced.SOURCES.md")

IPCC_SPM = "https://www.ipcc.ch/report/ar6/wg1/downloads/report/IPCC_AR6_WGI_SPM.pdf"
NASA_SUN = "https://science.nasa.gov/climate-change/faq/is-the-sun-causing-global-warming"
DOE_REPORT = "https://www.energy.gov/sites/default/files/2025-07/DOE_Critical_Review_of_Impacts_of_GHG_Emissions_on_the_US_Climate.pdf"
CURRY_SEP = "https://judithcurry.com/2025/09/02/doe-climate-assessment-report-feedback/"
NASEM = "https://www.nationalacademies.org/news/national-academies-publish-new-report-reviewing-evidence-for-greenhouse-gas-emissions-and-u-s-climate-health-and-welfare"
SCHMIDT_SOON = "https://www.realclimate.org/index.php/archives/2023/09/as-soon-as-possible/"
CERES_REPLY = "https://www.ceres-science.com/post/reply-to-erroneous-claims-by-realclimate-org-on-our-research-into-the-sun-s-role-in-climate-change"
COOK_2013 = "https://iopscience.iop.org/article/10.1088/1748-9326/8/2/024024"
LYNAS = "https://iopscience.iop.org/article/10.1088/1748-9326/ac2966"

# (key, kind, anchor_key, voice, text, basis, url, excerpt, description)
# kind: "root" | "support" (anchor = parent) | "challenge" (anchor = target)
# basis: one of backend/config/bases.pbtxt: EVIDENTIAL, AUTHORITY, DEFINITIONAL,
# NORMATIVE, INFERENTIAL.
#
# Shape: every claim answers its parent -- a reason for it, or a reply against
# it -- and a reply sits under the claim it answers, not beside it. Each branch
# runs in date order: the charge, the answer, the answer to that.
N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

# ---- Root ----------------------------------------------------------------------
N.append(("root", "root", None, "IPCC",
    "Humans have caused essentially all of the warming since the late 1800s, and it is already worsening weather extremes.",
    "", IPCC_SPM,
    "It is unequivocal that human influence has warmed the atmosphere, ocean and land.",
    "The UN climate panel's Sixth Assessment, Working Group I, Summary for Policymakers (August 2021), statement A.1. "
    "Its three pillars are below: how much of the warming is human (A.1.3), how strongly CO2 warms (A.4.4), and extremes (A.3). "
    "Each challenge is told in order: the charge, the answer, and the replies."))

# ---- The three pillars ----------------------------------------------------------
S("r_attr", "root", "IPCC",
  "Human-caused warming is 0.8 to 1.3°C since 1850-1900, best estimate 1.07°C: about all of the warming seen.",
  "EVIDENTIAL", IPCC_SPM,
  "The likely range of total human-caused global surface temperature increase from 1850–1900 to 2010–2019 is 0.8°C to 1.3°C, with a best estimate of 1.07°C.",
  "Statement A.1.3, August 2021. The same paragraph puts natural drivers at '–0.1°C to +0.1°C'.")
S("r_ecs", "root", "IPCC",
  "Doubling CO2 warms the planet about 3°C, likely 2.5 to 4°C.",
  "EVIDENTIAL", IPCC_SPM,
  "The AR6 assessed best estimate is 3°C with a likely range of 2.5°C to 4°C (high confidence), compared to 1.5°C to 4.5°C in AR5, which did not provide a best estimate.",
  "Statement A.4.4, August 2021: the 'climate sensitivity', the warming from doubled CO2 once the climate settles.")
S("r_ext", "root", "IPCC",
  "Human-caused warming is already affecting weather and climate extremes in every region.",
  "EVIDENTIAL", IPCC_SPM,
  "Human-induced climate change is already affecting many weather and climate extremes in every region across the globe.",
  "Statement A.3, August 2021.")

# ---- 1. The consensus counts (2013 - 2021) ------------------------------------
S("cons", "root", "John Cook",
  "Nearly all of the climate research that takes a position agrees: 97% of such papers say humans are causing global warming.",
  "AUTHORITY", COOK_2013,
  "Among abstracts expressing a position on AGW, 97.1% endorsed the consensus position that humans are causing global warming.",
  "Cook et al., Environmental Research Letters, May 2013. The same abstract says 66.4% of the abstracts took no position, the figure later critics seized on.")
C("cons_legates", "cons", "David Legates",
  "Counted against the standard definition, that most warming since 1950 is human, endorsement is just 0.3%.",
  "DEFINITIONAL", "https://link.springer.com/article/10.1007/s11191-013-9647-9",
  "shows just 0.3 % endorsement of the standard definition of consensus: that most warming since 1950 is anthropogenic.",
  "Legates, Soon, Briggs and Monckton, Science & Education, online August 2013. Willie Soon reappears below on the Sun.")
C("cons_legates_r", "cons_legates", "Mark Lynas",
  "Papers that take no position can't just be dropped from the count: most never needed to restate a settled finding.",
  "DEFINITIONAL", LYNAS,
  "it does not follow in our view that these analyses should be a priori excluded from the consensus.",
  "Lynas, Houlton and Perry, Environmental Research Letters, October 2021, Discussion. They don't name Legates; this is the point at issue.")
C("cons_tol", "cons", "Richard Tol",
  "The 97% claim, so often repeated in policy debates, does not stand.",
  "INFERENTIAL", "https://econpapers.repec.org/RePEc:eee:enepol:v:73:y:2014:i:c:p:701-705",
  "This claim, frequently repeated in debates about climate policy, does not stand.",
  "Energy Policy, October 2014. Tol, an economist, accepts human-caused warming; his quarrel is with the count.")
C("cons_tol_r", "cons_tol", "John Cook",
  "Tol's lower figure comes from a calculation error that invents about 300 rejection papers.",
  "EVIDENTIAL", "https://digitalcommons.mtu.edu/chemistry-fp/69",
  "We show that T14′s claims of a slightly lower consensus result from a basic calculation error that manufactures approximately 300 nonexistent rejection papers.",
  "Cook, Nuccitelli, Skuce et al., Energy Policy, October 2014, in the same issue.")
C("cons_tol2", "cons_tol_r", "Richard Tol",
  "The survey is still unsound: it never tested whether its raters differed, and many abstracts are unaccounted for.",
  "EVIDENTIAL", "https://doi.org/10.1088/1748-9326/11/4/048001",
  "It omits tests for systematic differences between raters. Many abstracts are unaccounted for.",
  "A comment in Environmental Research Letters, April 2016 (abstract read through the DOAJ index).")
C("cons_cook16", "cons_tol2", "John Cook",
  "Six independent surveys put agreement at 90-100% of publishing climate scientists, and it rises with expertise.",
  "AUTHORITY", "https://www.research.ed.ac.uk/en/publications/consensus-on-consensus-a-synthesis-of-consensus-estimates-on-huma/",
  "We demonstrate that this outcome is not unexpected because the level of consensus correlates with expertise in climate science.",
  "'Consensus on consensus', Environmental Research Letters, April 2016, with Oreskes, Doran, Anderegg and others, answering Tol by name. It also says agreement 'is shared by 90%–100% of publishing climate scientists according to six independent studies'.")
S("cons_lynas", "cons_cook16", "Mark Lynas",
  "A later survey of 88,125 papers put the consensus above 99%.",
  "EVIDENTIAL", LYNAS,
  "We conclude with high statistical confidence that the scientific consensus on human-caused contemporary climate change—expressed as a proportion of the total publications—exceeds 99% in the peer reviewed scientific literature.",
  "October 2021. They found 4 sceptical papers in a random 3,000, and 31 in all 88,125.")

# ---- 2. Was it the Sun? (2021 - 2023) -----------------------------------------
C("sun", "r_attr", "Ronan Connolly",
  "The IPCC's human attribution was premature: with other estimates of the Sun's output, recent warming could be mostly natural.",
  "EVIDENTIAL", "https://iopscience.iop.org/article/10.1088/1674-4527/21/6/131",
  "It appears that previous studies (including the most recent IPCC reports) which had prematurely concluded the former, had done so because they failed to adequately consider all the relevant estimates of TSI",
  "Connolly, Soon et al. (23 authors), Research in Astronomy and Astrophysics, April 2021, on Northern Hemisphere land. 'The former' is 'mostly human-caused'; TSI is total solar irradiance. It concedes 'it is currently warmer than the late 19th century'.")
C("sun_rb", "sun", "Richardson & Benestad",
  "Connolly et al. made a basic statistical error that overstated the Sun's effect.",
  "EVIDENTIAL", "https://iopscience.iop.org/article/10.1088/1674-4527/ac981c",
  "Connolly et al. committed a basic error in the choice of statistical methods and so overreported the effect of the Sun.",
  "Mark Richardson (NASA JPL) and Rasmus Benestad (Norwegian Meteorological Institute), same journal, November 2022: fitted together with human factors, the Sun's share of 1970-2005 warming is about -7% to +5%, not up to 64%.")
S("sun_rb_order", "sun_rb", "Mark Richardson",
  "The error is the order: they credited the Sun with everything it could explain first; fitting humans first leaves the Sun near zero.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2022/11/serious-mistakes-found-in-recent-paper-by-connolly-et-al/",
  "Doing humans first gives a solar effect near 0 %.",
  "His plain-language guest post on RealClimate, November 2022.")
C("sun_c23", "sun_rb", "Ronan Connolly",
  "Redone with the method the critics asked for and 27 solar records, the original conclusions hold.",
  "EVIDENTIAL", "https://iopscience.iop.org/article/10.1088/1674-4527/acf18e",
  "However, here we show that when applying multilinear regression analysis to an expanded and updated data set of 27 TSI series, the original conclusions of Connolly et al. are confirmed for all five ST data sets.",
  "Connolly, Soon et al., September 2023, their formal reply to Richardson & Benestad. It concludes it is 'still unclear' whether warming is mostly human, mostly natural or both. No further reply from Richardson & Benestad was found.")
C("sun_nasa", "sun", "NASA",
  "The Sun can't explain recent warming: its energy has shown no net increase since the 1950s.",
  "EVIDENTIAL", NASA_SUN,
  "The amount of solar energy Earth receives has followed the Sun’s natural 11-year cycle of small ups and downs with no net increase since the 1950s.",
  "NASA Science, page updated October 2024.")
S("sun_strat", "sun_nasa", "NASA",
  "And the pattern is wrong for the Sun: it would warm every layer of the atmosphere, but the stratosphere is cooling.",
  "EVIDENTIAL", NASA_SUN,
  "A second smoking gun is that if the Sun were responsible for global warming, we would expect to see warming throughout all layers of the atmosphere, from the surface to the upper atmosphere (stratosphere).",
  "The page continues: 'But what we actually see is warming at the surface and cooling in the stratosphere.'")
S("sun_santer", "sun_strat", "Benjamin Santer",
  "Measurements of that cooling up to the upper stratosphere rebut the claim that recent changes are natural, from the Sun or internal cycles.",
  "EVIDENTIAL", "https://phys.org/news/2023-05-atmospheric-evidence-human-caused-climate-co2.html",
  "This research undercuts and rebuts claims that recent atmospheric and surface temperature changes are natural, whether due to the Sun or due to internal cycles in the climate system.",
  "Santer on his May 2023 PNAS paper, which finds 'stratospheric cooling and tropospheric warming at all latitudes, with stratospheric cooling amplifying with height' (Santer et al., doi 10.1073/pnas.2300758120).")

# ---- 3. Does CO2 follow temperature? (2004 - 2012) ------------------------------
C("lag", "root", "Ian Clark",
  "CO2 can't be causing the warming: in the ice cores it follows temperature, by about 800 years.",
  "EVIDENTIAL", "https://ofcomswindlecomplaint.net/FullComplaint/p45.htm",
  "CO2 clearly cannot be causing temperature changes – it’s a product of temperature – it’s following temperature changes.",
  "Prof. Ian Clark (University of Ottawa) in Channel 4's 'The Great Global Warming Swindle', March 2007. The transcript is published by the film's critics. A moment earlier he says 'temperature is leading CO2 by 800 years.'")
C("lag_rc", "lag", "Gavin Schmidt",
  "The lag is real but misread: warming releases CO2, which then warms further, a feedback.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2007/03/swindled/",
  "The correct interpretation of this is well known: that there is a T-CO2 feedback",
  "William Connolley and Gavin Schmidt on RealClimate, the day after the broadcast. The same paragraph grants the 800-year lag is 'basically correct'.")
S("lag_sev", "lag_rc", "Jeff Severinghaus",
  "Orbital shifts start an ice age's end; CO2 doesn't begin the warming but amplifies it once under way.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2004/12/co2-in-ice-cores/",
  "In other words, CO2 does not initiate the warmings, but acts as an amplifier once they are underway.",
  "An ice-core scientist, December 2004, before the film. He adds that CO2 'could have caused the last 5/6 of the warming, but could not have caused the first 1/6'.")
C("lag_shakun", "lag", "Jeremy Shakun",
  "Measured worldwide rather than in Antarctica alone, temperature lagged CO2 at the end of the last ice age.",
  "EVIDENTIAL", "https://doi.org/10.1038/nature10915",
  "Here we construct a record of global surface temperature from 80 proxy records and show that temperature is correlated with and generally lags CO2 during the last (that is, the most recent) deglaciation.",
  "Shakun, Clark et al., Nature, April 2012 (abstract). Antarctica warmed first because ocean circulation moved heat between the hemispheres.")
C("lag_easter", "lag_shakun", "Don Easterbrook",
  "The paper takes correlation as proof of cause.",
  "INFERENTIAL", "https://wattsupwiththat.com/2012/04/08/did-shakun-et-al-really-prove-that-co2-precede-late-glacial-warming-part-1/",
  "Right off the bat, a most surprising conclusion in this paper is that the authors claim that correlation proves cause.",
  "A geologist, on Watts Up With That, four days after publication. He also disputes the ice-core dating.")
C("lag_eschen", "lag_shakun", "Willis Eschenbach",
  "Eighty proxies can't stand for the globe: they cover only 3% of its grid cells.",
  "EVIDENTIAL", "https://wattsupwiththat.com/2012/04/09/shakun-not-stirred-and-definitely-not-area-weighted/",
  "And for the Shakun2012 study, with only 3% of the gridcells containing proxies, this is a huge problem.",
  "April 2012. No reply from Shakun's team to either critique was found.")

# ---- 4. Do the models run hot? (2016 - 2025) ------------------------------------
C("hot", "r_ecs", "John Christy",
  "The models behind those numbers warm the atmosphere 2.5 times faster than the real world.",
  "EVIDENTIAL", "https://docs.house.gov/meetings/SY/SY00/20160202/104399/HHRG-114-SY00-Wstate-ChristyJ-20160202.pdf",
  "On average the models warm the global atmosphere at a rate 2.5 times that of the real world.",
  "Testimony to the House Science Committee, February 2016, comparing models with satellite and weather-balloon readings of the mid-troposphere. Christy runs the UAH satellite record.")
C("hot_schmidt", "hot", "Gavin Schmidt",
  "Christy's charts are built to lead to that conclusion by leaving out natural variability and the uncertainty in the observations.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2016/05/comparing-models-to-the-satellite-datasets/",
  "Christy's graphs are designed to lead you to a single conclusion (that the models are too sensitive to forcings), by eliminating consideration of the internal variability and structural uncertainty in the observations.",
  "RealClimate, May 2016, naming the testimony. He concedes in the same paragraph that 'while the apparent differences are reduced in the updated presentation, they have not disappeared.'")
S("hot_christy17", "hot", "John Christy",
  "The plain answer is that the models are too sensitive to added greenhouse gases.",
  "INFERENTIAL", "https://docs.house.gov/meetings/SY/SY00/20170329/105796/HHRG-115-SY00-Wstate-ChristyJ-20170329.pdf",
  "The most obvious answer is that the models are simply too sensitive to the extra GHGs that are being added to both the model and the real world.",
  "Testimony, March 2017: tropical bulk-atmosphere trends of +0.27°C a decade in the models against about +0.10 observed.")
S("hot_mck", "hot_christy17", "Ross McKitrick",
  "All 38 of the newest models overpredict, and matching the observations needs lower climate sensitivity.",
  "EVIDENTIAL", "https://doi.org/10.1029/2020EA001281",
  "We present evidence that consistency with observed warming would require lower model Equilibrium Climate Sensitivity (ECS) values.",
  "McKitrick and Christy, Earth and Space Science, September 2020, on the CMIP6 models over 1979-2014 (abstract).")
S("hot_doe", "hot_christy17", "DOE Climate Working Group",
  "The models generally run hot over the past few decades.",
  "EVIDENTIAL", DOE_REPORT,
  "Global climate models generally run \"hot\" in their description of the climate of the past few decades",
  "The Energy Department's July 2025 report by Christy, Curry, Koonin, McKitrick and Spencer (see the extremes branch).")
C("hot_haus", "hot", "Zeke Hausfather",
  "Models published over five decades predicted the warming that followed well.",
  "EVIDENTIAL", "https://doi.org/10.1029/2019GL085378",
  "We find that climate models published over the past five decades were skillful in predicting subsequent GMST changes, with most models examined showing warming consistent with observations…",
  "Hausfather, Drake, Abbott and Schmidt, Geophysical Research Letters, January 2020 (abstract). This is surface temperature (GMST), not the mid-troposphere Christy measures.")
C("hot_ipcc", "hot_mck", "Zeke Hausfather",
  "Some new models do run too hot, but the IPCC recognised it and didn't let them set its numbers.",
  "AUTHORITY", "https://science.gsfc.nasa.gov/600/public-nuggets/ClimateSimulations-nugget20220606.pdf",
  "The Intergovernmental Panel on Climate Change (IPCC), to its credit, has recognized this 'hot model' problem.",
  "Hausfather, Marvel, Schmidt, Nielsen-Gammon and Zelinka, Nature comment 'Climate simulations: recognize the hot model problem', May 2022 (as reproduced by NASA Goddard). A concession to the critics as well as a defence: the IPCC says its newest models 'show a higher average climate sensitivity than CMIP5 and the AR6 assessed best estimate'.")
S("hot_ipcc_obs", "hot_ipcc", "IPCC",
  "Its projections are checked against observed warming, not taken from the raw model average.",
  "EVIDENTIAL", IPCC_SPM,
  "For the first time in an IPCC report, assessed future changes in global surface temperature, ocean warming and sea level are constructed by combining multi-model projections with observational constraints based on past simulated warming",
  "Box SPM.1.4, August 2021.")

# ---- 5. Is the temperature record sound? (2011 - 2023) --------------------------
C("rec", "root", "Anthony Watts",
  "The thermometer record can't be trusted: about 96% of U.S. stations are badly placed.",
  "EVIDENTIAL", "https://heartland.org/wp-content/uploads/documents/2022_Surface_Station_Report.pdf",
  "This report finds approximately 96 percent of U.S. temperature stations fail to meet what the National Oceanic and Atmospheric Administration (NOAA) considers to be \"acceptable,\" uncorrupted placement.",
  "Heartland Institute, 'Corrupted Climate Stations', July 2022, from a survey of 128 stations. Watts has pressed the siting problem since his surfacestations.org project of 2007.")
C("rec_station", "rec", "Berkeley Earth",
  "Using Watts's own station ratings, poor siting doesn't bias the U.S. warming trend.",
  "EVIDENTIAL", "https://www.scitechnol.com/2327-4581/2327-4581-1-107.pdf",
  "…we conclude that station quality in the contiguous United States does not unduly bias the Berkeley Earth estimates of contiguous land surface average monthly temperature trends.",
  "Muller, Wurtele, Rohde et al., May 2013; the abstract opens 'A survey organized by A. Watts has thrown doubt...'. The poorly sited stations showed slightly less warming, not more.")
C("rec_uhi", "rec", "Berkeley Earth",
  "Nor does city heat: very rural stations alone show the same warming.",
  "EVIDENTIAL", "https://www.scitechnol.com/2327-4581/2327-4581-1-104.pdf",
  "…the difference of these is consistent with no urban heating effect over the period 1950 to 2010…",
  "Wickham, Rohde, Muller, Curry et al., March 2013: all 36,869 stations against 15,594 very rural ones. Judith Curry, a co-author, reappears in the extremes branch.")
C("rec_soon", "rec_uhi", "Willie Soon",
  "Rural-only records warm far less, 0.55°C a century against 0.89, so urban bias remains.",
  "EVIDENTIAL", "https://doi.org/10.3390/cli11090179",
  "The rural and urban blend indicates a long-term warming of 0.89 °C/century since 1850, while the rural-only indicates 0.55 °C/century.",
  "Soon, Connolly, Connolly et al. (37 authors), Climate, August 2023 (abstract): 'urbanization bias remains a substantial problem', and with solar records it is unclear whether warming is mostly human. Its solar fits draw the next reply.")
C("rec_schmidt", "rec_soon", "Gavin Schmidt",
  "Its solar fit revives a correlation that was bogus thirty years ago.",
  "INFERENTIAL", SCHMIDT_SOON,
  "A correlation that was bogus when it was proposed three decades ago keeps being reanimated",
  "RealClimate, 'As Soon as possible', 6 September 2023 (the first words of a longer sentence).")
C("rec_ceres", "rec_schmidt", "CERES team",
  "Schmidt's post adds nothing to the science.",
  "NORMATIVE", CERES_REPLY,
  "Therefore, scientifically speaking, his post doesn’t contribute in any productive or meaningful way.",
  "The Connolly-Soon group's blog, 8 September 2023.")
C("rec_schmidt2", "rec_ceres", "Gavin Schmidt",
  "Cherry-picked fits like theirs usually fail as soon as new data arrives.",
  "INFERENTIAL", SCHMIDT_SOON,
  "Statistical fits that have been cherry-picked very often fail as soon as there is new data available",
  "An update to the same post, 9 September 2023 (the first words of a longer sentence).")
S("r_muller", "r_attr", "Richard Muller",
  "A former skeptic's independent rebuild of the record found humans are almost entirely the cause.",
  "EVIDENTIAL", "https://archive.nytimes.com/www.nytimes.com/2012/07/30/opinion/the-conversion-of-a-climate-change-skeptic.html",
  "I'm now going a step further: Humans are almost entirely the cause.",
  "New York Times, 'The Conversion of a Climate-Change Skeptic', July 2012. His Berkeley Earth project rechecked the skeptics' issues, including urban heating 'using rural data alone'. Its funders include the Charles G. Koch Charitable Foundation (berkeleyearth.org/funders).")
S("r_watts_accept", "r_muller", "Anthony Watts",
  "Even Watts, the leading critic of the record, accepted the Berkeley results.",
  "EVIDENTIAL", "https://wattsupwiththat.com/2012/07/29/press-release-2/",
  "I fully accept the previous findings of these papers, including that of the Muller et al 2012 paper.",
  "29 July 2012, the day after the op-ed; in 2011 he had said he would accept their result 'even if it proves my premise wrong'. The same release announced a draft claiming U.S. trends were 'spuriously doubled', in which his co-author Steve McIntyre conceded a flaw two days later; it wasn't published in that form.")

# ---- 6. Are U.S. extremes getting worse? (Jul 2025 - Feb 2026) -----------------
C("doe", "r_ext", "DOE Climate Working Group",
  "Most U.S. extreme weather shows no long-term trend: more hurricanes, tornadoes, floods and droughts isn't supported by the record.",
  "EVIDENTIAL", DOE_REPORT,
  "Most extreme weather events in the U.S. do not show long-term trends. Claims of increased frequency or intensity of hurricanes, tornadoes, floods, and droughts are not supported by U.S. historical data",
  "The Energy Department's 'A Critical Review of Impacts of Greenhouse Gas Emissions on the U.S. Climate', July 2025, by John Christy, Judith Curry, Steven Koonin, Ross McKitrick and Roy Spencer, released with EPA's proposal to repeal the 2009 endangerment finding. "
  "What followed: the group was disbanded in September 2025, a federal court ruled in January 2026 that it had violated the Federal Advisory Committee Act, and EPA's final repeal (February 2026) said it 'does not rest on insufficiency of the climate change science'.")
S("doe_mck", "doe", "Ross McKitrick",
  "That chapter rests on the IPCC itself: 12 pages of its extracts contradict the alarm over extremes.",
  "EVIDENTIAL", "https://judithcurry.com/2026/02/21/clearing-up-some-misconceptions-about-the-doe-report/",
  "I had inserted into our extreme weather chapter 12 pages of extracts from IPCC reports that contradict media hysteria about extreme weather trends.",
  "Climate Etc., February 2026. He adds that the court's conditions bar the group from responding to the comments it received.")
C("doe_dessler", "doe", "Andrew Dessler",
  "The report's key claims, including no trends in extreme weather, are misleading or fundamentally wrong.",
  "EVIDENTIAL", "https://sites.google.com/tamu.edu/doeresponse",
  "Our review reveals that the DOE report's key assertions—including claims of no trends in extreme weather and the supposed broad benefits of carbon dioxide—are either misleading or fundamentally incorrect.",
  "A review by more than 85 scientists, edited by Dessler and Robert Kopp, submitted 2 September 2025. NPR's example: the report's drought claim ignores heat and evaporation, which also drive drought.")
C("doe_curry", "doe_dessler", "Judith Curry",
  "The review landed no strong punches; she wouldn't change any of the report's conclusions.",
  "NORMATIVE", CURRY_SEP,
  "in my initial assessment, the Dessler et al. report didn't land any strong punches on the DOE Report, and I wouldn't change any of the conclusions in the DOE Report in response.",
  "Climate Etc., 2 September 2025, the same day. She also gave 'a big bravo and kudos to Dessler et al., who are actually behaving like scientists.'")
S("doe_curry_hur", "doe_curry", "Judith Curry",
  "On hurricanes, big natural swings and short, patchy records mean any trend can't be confidently detected.",
  "EVIDENTIAL", CURRY_SEP,
  "The combination of high amplitude natural variability plus short and inhomogeneous data sets imply low confidence in the detection and attribution of any trends.",
  "Her answer to the review's 12 pages on hurricanes. On its heat-wave finding she wrote that 'something looks very off.'")
C("doe_curry_r", "doe_curry", "Andrew Dessler",
  "A review whose authors won't change a conclusion whatever is found is a sham, not a scientific debate.",
  "NORMATIVE", "https://skepticalscience.com/print.php?n=6342",
  "This is a recipe for a review process that is an unscientific sham and it would demonstrate in no uncertain terms that the DOE is uninterested in legitimate scientific debate.",
  "'The Fix is In', from his newsletter The Climate Brink, September 2025 (reposted by Skeptical Science), answering Curry's line by name.")
C("doe_nasem", "doe", "National Academies",
  "The U.S. record does show trends: more hot extremes and extreme single-day rainfall, fewer cold extremes.",
  "AUTHORITY", NASEM,
  "Trends observed include increases in hot extremes and extreme single-day precipitation events, declines in cold extremes, regional shifts in annual precipitation",
  "The National Academies of Sciences, Engineering, and Medicine, 17 September 2025, a fast-track review chaired by Shirley Tilghman. It answers the repeal proposal; it doesn't name the DOE report.")
S("doe_nasem_harm", "doe_nasem", "National Academies",
  "The harm from human-caused greenhouse gases is beyond scientific dispute.",
  "AUTHORITY", NASEM,
  "the evidence for current and future harm to human health and welfare created by human-caused greenhouse gases is beyond scientific dispute.",
  "The same release: the 2009 endangerment finding 'was accurate, has stood the test of time, and is now reinforced by even stronger evidence.'")

# ---- Emit ----------------------------------------------------------------------
def esc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')

ids = {}
lines = []
def step(*fields):
    lines.append("steps {\n  action {\n    username: \"guest\"")
    for k, v in fields:
        if isinstance(v, int):
            lines.append(f"    {k}: {v}")
        elif v:
            lines.append(f"    {k}: \"{esc(v)}\"")
    lines.append("  }\n}")

keys = [n[0] for n in N]
assert len(keys) == len(set(keys)), "duplicate keys"
valid_bases = {"", "EVIDENTIAL", "AUTHORITY", "DEFINITIONAL", "NORMATIVE", "INFERENTIAL"}
for n in N:
    assert n[5] in valid_bases, (n[0], n[5])
    assert n[2] is None or n[2] in keys[:keys.index(n[0])], ("anchor must come first", n[0], n[2])
excerpts = [n[7] for n in N]
assert len(excerpts) == len(set(excerpts)), "two claims quote the same words"

next_id = 1
lines.append('name: "ClimateCaseSourced"\n')
lines.append("# Whether humans are causing global warming, entered by one reader in the voices")
lines.append("# of the people who said each thing. Every claim carries the page it came from")
lines.append("# and the words on it; the sources were opened on 2026-10-30.")
lines.append("#")
lines.append("# Generated by generators/gen_climate_sourced.py; edit the data there and rerun it.\n")
step(("event_type", "CREATE_USER"))
for key, kind, anchor, voice, text, basis, url, excerpt, desc in N:
    if kind == "root":
        step(("event_type", "CREATE_DEBATE"), ("debate_topic", text), ("voice", voice),
             ("source_url", url), ("source_excerpt", excerpt))
        step(("event_type", "JOIN_DEBATE"), ("debate_id", 1))
        step(("event_type", "ENTER_DEBATE"), ("debate_id", 1))
        ids[key] = next_id
        next_id += 1
        continue
    target = ids[anchor]
    step(("event_type", "GO_TO_CLAIM"), ("claim_id", target))
    if kind == "support":
        step(("event_type", "ADD_CHILD_CLAIM"), ("claim_text", text), ("claim_description", desc),
             ("voice", voice), ("basis", basis), ("source_url", url), ("source_excerpt", excerpt))
    else:
        step(("event_type", "START_CHALLENGE_CLAIM"))
        step(("event_type", "ADD_CLAIM_TO_BE_CHALLENGED"), ("claim_id", target))
        step(("event_type", "OPEN_ADD_CHALLENGE"))
        step(("event_type", "SUBMIT_CHALLENGE_CLAIM"), ("claim_text", text), ("challenge_description", desc),
             ("voice", voice), ("basis", basis), ("source_url", url), ("source_excerpt", excerpt))
    ids[key] = next_id
    next_id += 1

total = next_id - 1
lines.append("steps {")
lines.append(f'  expectations {{ check_type: "COLLECTION_SIZE" expected_count: {total} }}')
lines.append("}")
io.open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")

# The sources, grouped by page, for a reader checking the case.
by_url = {}
for key, kind, anchor, voice, text, basis, url, excerpt, desc in N:
    by_url.setdefault(url, []).append((voice, excerpt))
md = ["# Sources behind ClimateCaseSourced.pbtxt", "",
      "Every page below was opened and quoted on 2026-10-30 by three research passes. PDFs were read as "
      "downloaded text; paywalled papers through their official abstracts (Crossref, Europe PMC, DOAJ), "
      "linked here by DOI. Nothing here is the reader's own claim.", ""]
for i, (url, uses) in enumerate(by_url.items(), 1):
    voices = ", ".join(sorted({v for v, _ in uses}))
    md.append(f"{i}. {url}  ")
    md.append(f"   voice: {voices}  ")
    for _, ex in uses:
        md.append(f"   > {ex}")
    md.append("")
io.open(OUT_SOURCES, "w", encoding="utf-8", newline="\n").write("\n".join(md))

print(f"wrote {OUT}: {total} claims, {len(lines)} lines")
print(f"wrote {OUT_SOURCES}: {len(by_url)} distinct source urls")
print(f"voices: {len({n[3] for n in N})}")
