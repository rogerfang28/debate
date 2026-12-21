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
#
# Second round, 2026-11-21: five more passes found replies to every challenge
# that had none, or noted that none exists, and added the hockey stick, the
# pause, climate sensitivity, CO2 saturation, cosmic rays, the carbon's source,
# adjustments to the record and disaster losses.
import io
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "ClimateCaseSourced.pbtxt")
OUT_SOURCES = os.path.join(HERE, "..", "ClimateCaseSourced.SOURCES.md")

IPCC_SPM = "https://www.ipcc.ch/report/ar6/wg1/downloads/report/IPCC_AR6_WGI_SPM.pdf"
NASA_SUN = "https://science.nasa.gov/climate-change/faq/is-the-sun-causing-global-warming"
NIPCC = "https://www.mannkal.org/downloads/environment/naturenothumanactivityrulesclimate.pdf"
MCK_JC18 = "https://judithcurry.com/2018/09/17/a-test-of-the-tropical-200-300-mb-warming-rate-in-climate-models/"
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
# Shape: the root is a topic, a statement nobody in particular makes, and each
# dispute is a subdebate under it (basis SUBDEBATE): a support when it says what
# the topic says, a challenge when it says the opposite. Inside a subdebate,
# every claim answers its parent -- a reason for it, or a reply against it --
# and a reply sits under the claim it answers, not beside it. Each branch runs
# in date order: the charge, the answer, the answer to that.
N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

# ---- Root ----------------------------------------------------------------------
# The IPCC's conclusion, put as a topic. Its three findings are subdebates for
# it, with the consensus counts; the ice-core lag and the temperature record are
# subdebates against it.
N.append(("root", "root", None, "",
    "Humans have caused essentially all of the warming since the late 1800s, and it is already worsening weather extremes.",
    "", "", "", ""))

# ---- The IPCC's three findings (August 2021) -------------------------------------
S("r_attr", "root", "IPCC",
  "Human-caused warming is 0.8 to 1.3°C since 1850-1900, best estimate 1.07°C: about all of the warming seen.",
  "SUBDEBATE", IPCC_SPM,
  "The likely range of total human-caused global surface temperature increase from 1850–1900 to 2010–2019 is 0.8°C to 1.3°C, with a best estimate of 1.07°C.",
  "Statement A.1.3, August 2021. The same paragraph puts natural drivers at '–0.1°C to +0.1°C'.")
S("r_ecs", "root", "IPCC",
  "Doubling CO2 warms the planet about 3°C, likely 2.5 to 4°C.",
  "SUBDEBATE", IPCC_SPM,
  "The AR6 assessed best estimate is 3°C with a likely range of 2.5°C to 4°C (high confidence), compared to 1.5°C to 4.5°C in AR5, which did not provide a best estimate.",
  "Statement A.4.4, August 2021: the 'climate sensitivity', the warming from doubled CO2 once the climate settles.")
S("r_ext", "root", "IPCC",
  "Human-caused warming is already affecting weather extremes in every region; the evidence on heatwaves, heavy rain, droughts and tropical cyclones has strengthened.",
  "SUBDEBATE", IPCC_SPM,
  "Human-induced climate change is already affecting many weather and climate extremes in every region across the globe.",
  "The Intergovernmental Panel on Climate Change, Sixth Assessment Report, Working Group I ('Climate Change 2021: The Physical Science Basis'), Summary for Policymakers, statement A.3, August 2021. "
  "It goes on: 'Evidence of observed changes in extremes such as heatwaves, heavy precipitation, droughts, and tropical cyclones, and, in particular, their attribution to human influence, has strengthened since AR5', "
  "its previous assessment. Pielke challenges the tropical-cyclone part below.")

# ---- 1. The consensus counts (2013 - 2021) ------------------------------------
S("cons", "root", "John Cook",
  "Nearly all of the climate research that takes a position agrees: 97% of such papers say humans are causing global warming.",
  "SUBDEBATE", COOK_2013,
  "Among abstracts expressing a position on AGW, 97.1% endorsed the consensus position that humans are causing global warming.",
  "Cook et al., Environmental Research Letters, May 2013. The same abstract says 66.4% of the abstracts took no position, the figure later critics seized on.")
C("cons_legates", "cons", "David Legates",
  "Counted against the standard definition, that most warming since 1950 is human, endorsement is just 0.3%.",
  "DEFINITIONAL", "https://link.springer.com/article/10.1007/s11191-013-9647-9",
  "shows just 0.3 % endorsement of the standard definition of consensus: that most warming since 1950 is anthropogenic.",
  "Legates, Soon, Briggs and Monckton, Science & Education, online August 2013: 'A Rejoinder to Agnotology, Scientific Consensus, and the Teaching and Learning of Climate Change', answering Bedford and Cook's June 2013 reply to their earlier paper. Willie Soon reappears below on the Sun.")
C("cons_tol", "cons", "Richard Tol",
  "Cook's 97% doesn't stand: his sample of papers isn't representative and includes many irrelevant ones, and his reported results are inconsistent and biased.",
  "INFERENTIAL", "https://econpapers.repec.org/RePEc:eee:enepol:v:73:y:2014:i:c:p:701-705",
  "The sample is not representative and contains many irrelevant papers.",
  "Energy Policy, October 2014: Tol's re-analysis of Cook's 2013 survey. Tol, an economist, accepts human-caused warming; his quarrel is with the count. "
  "The abstract calls the 97% claim, 'frequently repeated in debates about climate policy', one that 'does not stand', and adds that 'data quality is low' "
  "and that key results 'cannot be reproduced or tested'. It gives no corrected figure of its own; Cook's reply below speaks of Tol's 'slightly lower consensus'.")
C("cons_tol_r", "cons_tol", "John Cook",
  "Tol's lower figure comes from a calculation error that invents about 300 rejection papers.",
  "EVIDENTIAL", "https://digitalcommons.mtu.edu/chemistry-fp/69",
  "We show that T14′s claims of a slightly lower consensus result from a basic calculation error that manufactures approximately 300 nonexistent rejection papers.",
  "Cook, Nuccitelli, Skuce et al., Energy Policy, October 2014, in the same issue.")
C("cons_tol2", "cons", "Richard Tol",
  "The survey is still unsound: it never tested whether its raters differed, and many abstracts are unaccounted for.",
  "EVIDENTIAL", "https://doi.org/10.1088/1748-9326/11/4/048001",
  "It omits tests for systematic differences between raters. Many abstracts are unaccounted for.",
  "A comment in Environmental Research Letters, April 2016 (abstract read through the DOAJ index). It doesn't defend the calculation Cook faulted (cons_tol_r); it raises new faults in the survey.")
S("cons_cook16", "cons", "John Cook",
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
  "Connolly et al. fitted the Sun to the warming first and humans to what was left; fitted together, the Sun's share of 1970-2005 warming is about -7% to +5%, not up to 64%.",
  "EVIDENTIAL", "https://iopscience.iop.org/article/10.1088/1674-4527/ac981c",
  "Connolly et al. committed a basic error in the choice of statistical methods and so overreported the effect of the Sun.",
  "Mark Richardson (NASA JPL) and Rasmus Benestad (Norwegian Meteorological Institute), Research in Astronomy and Astrophysics, November 2022, answering Connolly, Soon et al. (2021) in the same journal. "
  "The error, in their words, is 'sequential rather than simultaneous regression': Connolly et al. 'first regress' temperature against the Sun's output alone, and either order 'is well-known to give inaccurate results'. "
  "The figures are for Northern Hemisphere land.")
S("sun_rb_order", "sun_rb", "Mark Richardson",
  "The error is the order: they credited the Sun with everything it could explain first; fitting humans first leaves the Sun near zero.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2022/11/serious-mistakes-found-in-recent-paper-by-connolly-et-al/",
  "Doing humans first gives a solar effect near 0 %.",
  "His plain-language guest post on RealClimate, November 2022.")
C("sun_c23", "sun_rb", "Ronan Connolly",
  "Redone with the method the critics asked for and 27 solar records, the original conclusions hold.",
  "EVIDENTIAL", "https://iopscience.iop.org/article/10.1088/1674-4527/acf18e",
  "However, here we show that when applying multilinear regression analysis to an expanded and updated data set of 27 TSI series, the original conclusions of Connolly et al. are confirmed for all five ST data sets.",
  "Connolly, Soon et al., September 2023, their formal reply to Richardson & Benestad. It concludes it is 'still unclear' whether warming is mostly human, mostly natural or both.")
C("sun_nasa", "sun", "NASA",
  "The Sun can't explain recent warming: its energy has shown no net increase since the 1950s.",
  "EVIDENTIAL", NASA_SUN,
  "The amount of solar energy Earth receives has followed the Sun’s natural 11-year cycle of small ups and downs with no net increase since the 1950s.",
  "NASA Science, page updated October 2024.")
C("sun_strat", "sun", "NASA",
  "The pattern is wrong for the Sun: it would warm every layer of the atmosphere, but the stratosphere is cooling.",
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
  "SUBDEBATE", "https://ofcomswindlecomplaint.net/FullComplaint/p45.htm",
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
  "April 2012.")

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
S("hot_doe", "hot", "DOE Climate Working Group",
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
  "SUBDEBATE", "https://heartland.org/wp-content/uploads/documents/2022_Surface_Station_Report.pdf",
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
C("rec_schmidt", "sun", "Gavin Schmidt",
  "The Connolly-Soon group's solar fit revives a thirty-year-old match between the Sun's cycle length and temperature that was bogus from the start.",
  "INFERENTIAL", SCHMIDT_SOON,
  "A correlation that was bogus when it was proposed three decades ago keeps being reanimated by ever more desperate arithmetical gymnastics and sold as something else entirely.",
  "Gavin Schmidt on RealClimate, 'As Soon as possible', 6 September 2023, on Soon, Connolly et al. 2023, which redid the solar fit with rural-only temperature records. "
  "Earlier in the post he describes Friis-Christensen and Lassen's 1991 correlation 'between solar cycle length' and global temperatures, 'marred by an unreported shift in the smoothing method', "
  "and says one of the group's solar records (Hoyt and Schatten's) 'relied on the SCL' (solar cycle length). Later reassessments, he writes, 'find no relationship between SCL and the modern rise in temperatures'.")
C("rec_ceres", "rec_schmidt", "CERES team",
  "Schmidt's post adds nothing: its claims are false, misleading or already answered in our paper, which tried 27 records of the Sun's output and got similar results.",
  "NORMATIVE", CERES_REPLY,
  "Anybody with scientific training (or even just a careful reader) who actually reads our paper will be able to see that each of the claims in Dr. Schmidt’s recent blog-post are either false, misleading or already clearly addressed by our paper.",
  "The CERES team, the authors Schmidt criticised (Willie Soon, Ronan Connolly and Michael Connolly), on their group's blog, 8 September 2023. "
  "They write that their 2023 paper 'considered a total of 27 different TSI reconstructions and we still reached similar conclusions' (TSI: the Sun's total output), "
  "and call Schmidt's use of their rural stations 'a rather clever, but deceptive, misrepresentation of the data'. Their next sentence: his post 'doesn’t contribute in any productive or meaningful way'.")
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
# ---- 6. Are U.S. extremes getting worse? (Jul 2025 - Feb 2026) -----------------
C("doe", "r_ext", "DOE Climate Working Group",
  "Most U.S. extreme weather shows no long-term trend: more hurricanes, tornadoes, floods and droughts isn't supported by the record.",
  "EVIDENTIAL", DOE_REPORT,
  "Most extreme weather events in the U.S. do not show long-term trends. Claims of increased frequency or intensity of hurricanes, tornadoes, floods, and droughts are not supported by U.S. historical data",
  "The Energy Department's 'A Critical Review of Impacts of Greenhouse Gas Emissions on the U.S. Climate', July 2025, by John Christy, Judith Curry, Steven Koonin, Ross McKitrick and Roy Spencer, released with EPA's proposal to repeal the 2009 endangerment finding. "
  "What followed: the group was disbanded in September 2025, a federal court ruled in January 2026 that it had violated the Federal Advisory Committee Act, and EPA's final repeal (February 2026) said it 'does not rest on insufficiency of the climate change science'.")
S("doe_mck", "doe", "Ross McKitrick",
  "The report's extreme-weather chapter rests on the IPCC itself: it carries 12 pages of IPCC extracts that contradict media alarm about extreme-weather trends.",
  "EVIDENTIAL", "https://judithcurry.com/2026/02/21/clearing-up-some-misconceptions-about-the-doe-report/",
  "I had inserted into our extreme weather chapter 12 pages of extracts from IPCC reports that contradict media hysteria about extreme weather trends.",
  "Ross McKitrick, one of the five who wrote the DOE report (with Judith Curry, John Christy, Steve Koonin and Roy Spencer), on Climate Etc., 21 February 2026. "
  "He is answering a newsletter that quoted his email 'The extreme weather alarmism angle has been non-stop for years': he says the omitted part changes its meaning, "
  "because what he wanted repeated 'was material from the IPCC'. He adds that the court's conditions bar the group from responding to the comments it received.")
C("doe_dessler", "doe", "Andrew Dessler",
  "The report's key claims, including no trends in extreme weather, are misleading or wrong, reached by cherry-picking evidence, overstating uncertainty and misquoting research.",
  "EVIDENTIAL", "https://sites.google.com/tamu.edu/doeresponse",
  "Our review reveals that the DOE report's key assertions—including claims of no trends in extreme weather and the supposed broad benefits of carbon dioxide—are either misleading or fundamentally incorrect.",
  "'Climate Experts’ Review of the DOE Climate Working Group Report', by over 85 scientists, edited by Andrew Dessler and Robert Kopp, submitted 2 September 2025. "
  "Its summary page names the faults: 'selective filtering of evidence', 'overemphasis of uncertainties' and 'misquoting peer-reviewed research'; the worked examples are in the review's chapters. "
  "NPR's example: the report's drought claim ignores heat and evaporation, which also drive drought.")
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
  "The National Academies of Sciences, Engineering, and Medicine, 17 September 2025, a fast-track review chaired by Shirley Tilghman. It answers the repeal proposal; it doesn't name the DOE report. The same release concludes that the harm from human-caused greenhouse gases is 'beyond scientific dispute'.")

# ===== Second research round, 2026-11-21 ========================================
# Five passes: replies to every challenge that had none (or a note that none
# exists), and the disputes the first round left out: the hockey stick, the
# pause, climate sensitivity, CO2 saturation, cosmic rays, where the extra CO2
# comes from, adjustments to the record, and disaster losses.

# ---- 1b. The consensus counts: replies ------------------------------------------
C("cons_legates_skuce", "cons_legates", "Andy Skuce",
  "Counting only papers that state a quantified human share is absurd: by that test plate tectonics would have zero consensus.",
  "DEFINITIONAL", "https://skepticalscience.com/print.php?n=3717",
  "If they applied the same criteria to plate tectonics they would get a consensus of zero, which is equally absurd.",
  "Skuce, Cook, Richardson, Winkler, Rice, Green, Jacobs and Nuccitelli, Bulletin of Science, Technology & Society, online May 2017 (doi 10.1177/0270467617702781), as summarised by Skuce on Skeptical Science, 3 May 2017. It names Legates et al. (2013) and its 0.3%.")
S("cons_legates_r", "cons_legates_skuce", "Mark Lynas",
  "Papers that take no position can't just be dropped from the count: most never needed to restate a settled finding.",
  "DEFINITIONAL", LYNAS,
  "it does not follow in our view that these analyses should be a priori excluded from the consensus.",
  "Lynas, Houlton and Perry, Environmental Research Letters, October 2021, Discussion. They don't name Legates; this is the point at issue.")
C("cons_cook16_tol", "cons_cook16", "Richard Tol",
  "The other surveys reach such high agreement only by restricting their samples in ways that look plausible but are arbitrary.",
  "INFERENTIAL", "https://richardtol.blogspot.com/2016/04/misrepresentation-and-consensus.html",
  "However, these high rates of consensus are only found if the sample is restricted in a way that is superficially plausible but ultimately arbitrary.",
  "His blog, 13 April 2016, the day 'Consensus on consensus' appeared. He grants that earlier studies found agreement that warming is 'at least partly caused by humans'. No formal journal reply was found.")

# ---- 2b. The Sun: replies ----------------------------------------------------------
C("sun_c23_chatz", "sun_c23", "Theodosios Chatzistergos",
  "The Hoyt and Schatten solar record, central to the Connolly group's big solar role, only matched temperature because of processing errors.",
  "EVIDENTIAL", "https://doi.org/10.1007/s11207-024-02262-6",
  "Overall, we find that the previously reported agreement of the HS93 TSI series to temperature on Earth was purely due to improper analysis and artefacts of the processing.",
  "Max Planck Institute for Solar System Research, Solar Physics, February 2024. It names Connolly et al. (2021, 2023) and Soon et al. (2023). It addresses one of their 27 solar records. No reply from the Connolly group was found.")
C("sun_nasa_acrim", "sun_nasa", "Ronan Connolly",
  "'No increase' depends on which satellite record you trust: the ACRIM one shows the Sun brightening from 1980 to 2000, the PMOD one doesn't.",
  "EVIDENTIAL", "https://arxiv.org/pdf/2105.12126",
  "Because the ACRIM composite implies a general increase in TSI from 1980 to 2000 followed by a general decrease to present, while the PMOD composite implies a general decrease in TSI over the entire period, this significantly alters the long-term trends.",
  "Connolly, Soon et al., Research in Astronomy and Astrophysics, April 2021 (arXiv text, section 2), against the IPCC's view that solar output has fallen since the 1950s, which NASA's page repeats. It grants that 'the PMOD dataset implies that none of the observed warming since the late-1970s could be due to solar variability'. Co-author Richard Willson led the ACRIM missions.")
C("sun_acrim_r", "sun_nasa_acrim", "Theodosios Chatzistergos",
  "ACRIM's 1986-1996 rise comes from a sudden sensitivity change in one satellite instrument in 1989; magnetic-field records back the other composites.",
  "EVIDENTIAL", "https://arxiv.org/pdf/2303.03046",
  "shows a significant increase from 1986 to 1996, which is attributed to the sudden change in the sensitivity of the Nimbus-7 Earth Radiation Budget (ERB) radiometer in 1989",
  "Chatzistergos, Krivova and Yeo (Max Planck), review in the Journal of Atmospheric and Solar-Terrestrial Physics, 2023 (arXiv, October 2023). They grant that the size 'and even the presence' of any long-term change over the satellite era remains uncertain.")
C("sun_doe_strat", "sun_santer", "DOE Climate Working Group",
  "Since 2000 the lower stratosphere has warmed while the surface kept warming, which models don't show and the human fingerprint doesn't fit.",
  "EVIDENTIAL", DOE_REPORT,
  "Stratospheric warming since 2000 coincides with continued surface and tropospheric warming, a pattern that is not found in climate model simulations and is not apparently consistent with the anthropogenic fingerprint.",
  "Section 5.5, July 2025, citing Santer et al. (2023). It acknowledges that ozone depletion and recovery also affect this layer. Santer's claim concerns the mid-to-upper stratosphere.")
C("sun_santer26", "sun_doe_strat", "Benjamin Santer",
  "Lower-stratosphere cooling slowed as ozone recovered, but mid-to-upper stratosphere cooling continued; the DOE claim is factually wrong.",
  "EVIDENTIAL", "https://doi.org/10.1029/2025AV002196",
  "The claim to the contrary made in the recent US Department of Energy review of climate science is factually incorrect.",
  "Santer, Solomon, Thompson and Fu, AGU Advances, February 2026 (summary via Crossref). It says 'strong cooling of the mid‐ to upper stratosphere continued unabated'.")

# ---- 2c. Cosmic rays (2007 - 2021) -----------------------------------------------
C("cr_svens", "r_attr", "Henrik Svensmark",
  "Much of the 20th century's warming was probably due to fewer cosmic rays reaching Earth, and so fewer low clouds.",
  "INFERENTIAL", "https://ftp.space.dtu.dk/pub/Henrik/FB/Svensmark2007(Cosmoclimatology).pdf",
  "Here is prima facie evidence for suspecting that much of the warming of the world during the 20th century was due to a reduction in cosmic rays and in low-cloud cover.",
  "'Cosmoclimatology: a new theory emerges', Astronomy & Geophysics, February 2007 (doi 10.1111/j.1468-4004.2007.48118.x; his institute's copy). A more active Sun shields Earth from cosmic rays, which he argues help seed clouds. It predates AR6 but targets the same attribution, which AR4 already made.")
S("cr_svens21", "cr_svens", "Henrik Svensmark",
  "The IPCC counts only changes in the Sun's direct light, so its assumption that the Sun barely matters doesn't fit the observations.",
  "INFERENTIAL", "https://jbpress.ismedia.jp/articles/-/66780",
  "Thus, the IPCC's assumption that the Sun's influence is insignificant does not match the observations.",
  "'Can the IPCC neglect the sun?', JBpress (English), 4 September 2021, written in response to AR6.")
C("cr_lockwood", "cr_svens", "Mike Lockwood",
  "For the past 20 years every solar trend, cosmic rays included, has gone the wrong way to explain the warming.",
  "EVIDENTIAL", "https://doi.org/10.1098/rspa.2007.1880",
  "Here we show that over the past 20 years, all the trends in the Sun that could have had an influence on the Earth's climate have been in the opposite direction to that required to explain the observed rise in global mean temperatures.",
  "Lockwood and Fröhlich, Proceedings of the Royal Society A, July 2007. The same abstract grants the Sun 'may well have been a factor in post-industrial climate change in the first half of the last century.'")
C("cr_svens_reply", "cr_lockwood", "Henrik Svensmark",
  "The Sun's cycle still shows plainly in the air above the surface and in the ocean; the surface record is the poor guide.",
  "EVIDENTIAL", "https://ftp.space.dtu.dk/pub/Henrik/FB/Svensmark2007(Reply).pdf",
  "Yet over the past 20 years the solar cycle remains fully apparent in variations both of tropospheric air temperature and of ocean sub-surface water temperature",
  "Svensmark and Friis-Christensen, Danish National Space Center Scientific Report 3/2007, not peer-reviewed. It concerns the 11-year cycle, not a long-term trend; they grant it is 'customary to attribute to greenhouse gases' the warming not due to the Sun.")
C("cr_cloud", "cr_svens", "CERN CLOUD experiment",
  "Lab measurements at CERN show cosmic-ray changes barely affect how new particles form, so they don't appreciably affect climate that way.",
  "EVIDENTIAL", "https://doi.org/10.1126/science.aaf2649",
  "A considerable fraction of nucleation involves ions, but the relatively weak dependence on ion concentrations indicates that for the processes studied, variations in cosmic ray intensity do not appreciably affect climate through nucleation in the present-day atmosphere.",
  "Dunne, Gordon, Kürten, Kirkby, Carslaw et al., Science, October 2016 (abstract). Note 'for the processes studied': it tests new-particle formation, not every route from ions to clouds.")
C("cr_svens17", "cr_cloud", "Henrik Svensmark",
  "Ions also speed the growth of small particles to cloud-seeding size, a mechanism the earlier models left out.",
  "EVIDENTIAL", "https://www.nature.com/articles/s41467-017-02082-2",
  "We show that the mass-flux of small ions can constitute an important addition to the growth caused by condensation of neutral molecules.",
  "Svensmark, Enghoff, Shaviv and Svensmark, Nature Communications, December 2017. It grants: 'Under atmospheric conditions the growth from ions can constitute several percent of the neutral growth.'")
# answers cr_svens17 (Svensmark et al., Dec 2017)
C("cr_gordon17", "cr_svens17", "Hamish Gordon",
  "The ion effect is real but small, about 5% of growth, and ions barely change over decades, so it still makes no appreciable difference to clouds.",
  "INFERENTIAL", "https://www.sciencemediacentre.org/expert-reaction-to-study-looking-at-cosmic-rays-cloud-formation-and-climate/",
  "this article is still unlikely to change the conclusion of previous studies, that the effects of changing ion concentrations on cloud seeds are negligibly small in the present day atmosphere.",
  "Postdoctoral researcher at the University of Leeds and a co-author of the CLOUD paper in cr_cloud. Expert reaction for the UK Science Media Centre, 19 December 2017, the day the paper came out; not peer-reviewed. He calls the result 'interesting and plausible' and says it 'may prove an important contribution to aerosol microphysics'; his point is that the authors did not model how it would change particle numbers in the air. No peer-reviewed reply to the paper was found.")
# answers cr_svens_reply (Svensmark & Friis-Christensen, DNSC report 3/2007)
C("cr_benestad07", "cr_svens_reply", "Rasmus Benestad",
  "Their ocean data look local, not global, and the global surface record already covers the oceans; a signal stronger higher up points to the Sun's UV, not cosmic-ray clouds.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/wp-json/wp/v2/posts/476",
  "Svensmark and Friis-Christensen do not disclose the geographical coverage of the ocean temperature they use to correlate with GCR, but the strong annual cycle and inter-annual variations are typical characteristics of local observations rather than global fluctuations.",
  "Climate scientist at the Norwegian Meteorological Institute. 'Cosmic rays don't die so easily', RealClimate, 4 October 2007 (blog, not peer-reviewed; byline 'rasmus' on the archived page). The post's normal address now returns 404, so the link is RealClimate's own copy of the post. He grants 'we cannot rule out that solar activity influences our climate in ways that do not involve GCR and clouds'. No reply from Lockwood or Frohlich to the report itself was found.")

# ---- 2d. Is the CO2 rise ours? (2017 - 2019) -------------------------------------
C("co2_harde", "r_attr", "Hermann Harde",
  "Human emissions caused only 15% of the CO2 rise since industrialisation; most of it is natural.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2017/02/something-harde-to-believe/",
  "Human emissions only contribute 15% to the CO2 increase over the Industrial Era.",
  "Harde (physicist, Helmut Schmidt University, Hamburg), Global and Planetary Change, February 2017 (doi 10.1016/j.gloplacha.2017.02.009). The paper is paywalled; this is its conclusion as listed verbatim by RealClimate the next day.")
C("co2_kohler", "co2_harde", "Peter Köhler",
  "Harde confuses how long one molecule stays airborne with how long the added CO2 lasts, so his conclusion is wrong.",
  "INFERENTIAL", "https://www.soest.hawaii.edu/oceanography/faculty/zeebe_files/Publications/KoehlerGPC17.pdf",
  "Harde (2017) therefore reaches an incorrect conclusion about the role of anthropogenic CO2 emissions.",
  "Köhler, Hauck, Völker, Wolf-Gladrow, Butzin, Halpern, Rice and Zeebe, comment in the same journal, May 2018 (doi 10.1016/j.gloplacha.2017.09.015; Zeebe's copy). A molecule lasts a few years in the air; the excess CO2 lasts centuries.")
C("co2_harde19", "co2_kohler", "Hermann Harde",
  "A model with temperature-driven natural emissions fits the observations best: temperature, not people, mainly drives the CO2 rise.",
  "INFERENTIAL", "https://sciencepublishinggroup.com/article/10.11648/j.earth.20190803.13",
  "not really human activities are responsible for the observed CO2 increase and the expected temperature rise in the atmosphere, but just opposite the temperature itself dominantly controls the CO2 increase",
  "'What Humans Contribute to Atmospheric CO2', Earth Sciences (Science Publishing Group), June 2019; it cites Köhler et al.")
C("co2_isotopes", "co2_harde19", "Royal Society",
  "The carbon's chemical fingerprint and the slow fall in oxygen show the extra CO2 mostly comes from burning fossil fuels.",
  "EVIDENTIAL", "https://royalsociety.org/topics-policy/projects/climate-change-evidence-causes/question-3",
  "Measured decreases in the fraction of other forms of carbon (the isotopes 14C and 13C) and a small decrease in atmospheric oxygen concentration (observations of which have been available since 1990) show that the rise in CO2 is largely from combustion of fossil fuels (which have low 13C fractions and no 14C).",
  "'Climate change: evidence and causes', Question 3, with the US National Academy of Sciences. Fossil carbon has no carbon-14 and little carbon-13, and burning it uses up oxygen.")

# ---- 3b. The ice-core lag: replies --------------------------------------------------
C("lag_parrenin", "lag", "Frédéric Parrenin",
  "With a better way of dating the air in ice cores, Antarctic temperature and CO2 rose together, not 800 years apart.",
  "EVIDENTIAL", "https://doi.org/10.1126/science.1226368",
  "We find no significant asynchrony between them, indicating that Antarctic temperature did not begin to rise hundreds of years before the concentration of atmospheric CO2, as has been suggested by earlier studies.",
  "Parrenin, Masson-Delmotte, Köhler et al., Science, March 2013 (abstract), dating the air bubbles in five Antarctic cores with nitrogen-15.")
C("lag_parrenin_r", "lag_parrenin", "Jai Chowdhry Beeman",
  "Not quite together: at the start and end of the last deglaciation, Antarctic temperature probably led CO2 by about 500 years.",
  "EVIDENTIAL", "https://cp.copernicus.org/articles/15/913/2019/",
  "Antarctic temperature most likely led CO2 by several centuries",
  "Chowdhry Beeman, Gest, Parrenin et al., Climate of the Past, May 2019, with the better-dated WAIS Divide record: leads of 570 and 532 years, none at the midpoint. Parrenin's own group; it treats the phasing as carbon-cycle complexity, not as evidence against CO2's warming effect.")
C("lag_easter_r", "lag_easter", "Jeremy Shakun",
  "It isn't just correlation: a climate model driven by greenhouse gases alone reproduces most of the warming at the 80 sites.",
  "INFERENTIAL", "https://courses.seas.harvard.edu/climate/seminars/pdfs/Shakunetal2012.pdf",
  "its similarity to the ALL stack suggests that greenhouse gases can explain most of the mean warming at these 80 sites",
  "Shakun, Clark et al., Nature, April 2012 (doi 10.1038/nature10915), the paper itself: it predates the blog post but addresses its point. It grants that about 0.3°C of warming came before CO2 rose: 'This finding suggests that CO2 was not the cause of initial warming.'")
C("lag_eschen_r", "lag_eschen", "Chris Colose",
  "Complaints about how the proxies were weighted don't matter much: the results barely change with the averaging method.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2012/04/unlocking-the-secrets-to-ending-an-ice-age/",
  "like criticizing the way they did the weighting of their proxy records, though the results aren’t too sensitive to their averaging method",
  "Guest post on RealClimate, 28 April 2012, linking the WUWT critiques.")
C("lag_eschen_model", "lag_eschen", "Jeremy Shakun",
  "In a climate model, the 80 proxy sites track the true global average closely, so they represent the globe fairly well.",
  "EVIDENTIAL", "https://courses.seas.harvard.edu/climate/seminars/pdfs/Shakunetal2012.pdf",
  "suggesting that the proxy sites represent the globe fairly well, although the amplitude of warming is slightly smaller in the stack",
  "Shakun et al., Nature, April 2012: the model's 80-site average against its true global mean.")

# ---- 4b. The models: replies ------------------------------------------------------
C("hot_rss", "hot", "Carl Mears",
  "A corrected satellite record shows much more mid-atmosphere warming than the old version, especially after 1998.",
  "EVIDENTIAL", "https://doi.org/10.1175/JCLI-D-15-0744.1",
  "The new dataset shows substantially increased global-scale warming relative to the previous version of the dataset, particularly after 1998.",
  "Mears and Wentz (Remote Sensing Systems), Journal of Climate, 2016 (abstract). It doesn't discuss models; RSS's own site still says the troposphere 'has not warmed quite as fast as most climate models predict'.")
C("hot_spencer_rss", "hot_rss", "Roy Spencer",
  "The extra warming is spurious: RSS left in a drifting calibration on one old satellite, and weather balloons agree better with UAH.",
  "EVIDENTIAL", "https://www.drroyspencer.com/2016/03/comments-on-new-rss-v4-pause-busting-global-temperature-dataset/",
  "The evidence suggests that the new RSS v4 MT dataset has spurious warming due to a lack of correction for calibration drift in the NOAA-14 MSU instrument.",
  "His blog, 4 March 2016, with Christy; they run the rival UAH record. No reply from Mears was found.")
C("hot_mcintyre", "hot_schmidt", "Steve McIntyre",
  "Even allowing for the uncertainties Schmidt cites, a model run beats the observed trend over 99.5% of the time: a real warm bias.",
  "INFERENTIAL", "https://climateaudit.org/2016/05/05/schmidts-histogram-diagram-doesnt-refute-christy/",
  "These values demonstrate a very substantial warm bias in models, as reported by Christy, a bias which cannot be dismissed by mere arm-waving about “uncertainties” in Schmidt style.",
  "Climate Audit, 5 May 2016, answering the same argument Schmidt had made on Twitter, two days before his RealClimate post.")
C("hot_benestad", "hot_mcintyre", "Rasmus Benestad",
  "Setting the average of model runs against observations is flawed: an average is a statistic, not a measurement like the observations.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2017/03/the-true-meaning-of-numbers/",
  "This is a flawed comparison because it compares a statistical parameter with a variable.",
  "RealClimate, 2 March 2017, on Christy's model-average chart. It doesn't name McIntyre.")
C("hot_mck18", "hot_benestad", "Ross McKitrick",
  "Tested model by model, not as an average: every model warms the upper tropical air faster than observed, most significantly so.",
  "EVIDENTIAL", "https://doi.org/10.1029/2018EA000401",
  "Comparing modeled to observed trends over the past 60 years using a persistence‐robust variance estimator shows that all models warm more rapidly than observations and in the majority of individual cases the discrepancy is statistically significant.",
  "McKitrick and Christy, Earth and Space Science, September 2018, on the tropical 200-300 hPa layer (abstract).")
C("hot_santer", "hot_christy17", "Benjamin Santer",
  "Too-sensitive models are unlikely to explain the gap; flawed post-2000 inputs such as volcanic and solar data partly do.",
  "EVIDENTIAL", "https://doi.org/10.1038/ngeo2973",
  "It is also unlikely that this asymmetry is due to the combined effects of internal variability and a model error in climate sensitivity.",
  "Santer, Fyfe, Mears, Wentz, Mann et al., Nature Geoscience, June 2017 (abstract). It grants that 'over most of the early twenty-first century, however, model tropospheric warming is substantially larger than observed'.")
C("hot_mck_haus", "hot_haus", "Ross McKitrick",
  "With the Pinatubo eruption and El Niños removed, Hansen's 1988 forecasts overshoot; the paper's statistics are misspecified and uninformative.",
  "INFERENTIAL", "https://judithcurry.com/2020/01/17/explaining-the-discrepancies-between-hausfather-et-al-2019-and-lewiscurry-2018/",
  "So I don’t think their paper is informative as an exercize in climate model evaluation.",
  "Guest post on Climate Etc., 17 January 2020 ('exercize' as on the page). He praises the paper's finding that IPCC emission scenarios ran high. No reply from Hausfather was found.")
C("hot_doe_low", "hot_ipcc", "DOE Climate Working Group",
  "Setting aside the hottest models isn't enough: even the low-sensitivity models warm the troposphere too much, so true sensitivity is lower still.",
  "EVIDENTIAL", DOE_REPORT,
  "If future climate models were to realistically represent global tropospheric warming, they would likely be less sensitive than even the low-ECS members of the CMIP6 ensemble.",
  "July 2025 report, Section 5.3. It doesn't name Hausfather 2022. Section 5.2 grants that 'the low-ECS models track the post-1980 historical warming record reasonably well' at the surface.")

# ---- 5b. The temperature record: replies -----------------------------------------
C("rec_watts12", "rec_station", "Anthony Watts",
  "Those findings fit the old station ratings, but a new rating method finds siting does affect temperature trends.",
  "EVIDENTIAL", "https://wattsupwiththat.com/2012/07/29/press-release-2/",
  "The new rating method employed finds that station siting does indeed have a significant effect on temperature trends.",
  "29 July 2012. Just before this he says 'I fully accept the previous findings of these papers, including that of the Muller et al 2012 paper', meaning the siting papers. His co-author McIntyre conceded a flaw in the draft two days later, and it wasn't published in that form.")
C("rec_watts15", "rec_station", "Anthony Watts",
  "Using 410 stations that never moved or changed, the well-sited ones show only about two-thirds the U.S. warming of poorly sited ones.",
  "EVIDENTIAL", "https://wattsupwiththat.com/2015/12/17/press-release-agu15-the-quality-of-temperature-station-siting-matters-for-temperature-trends/",
  "The United States temperature trends estimated from the relatively few stations in the classes with minimal artificial impact are found to be collectively about 2/3 as large as US trends estimated in the classes with greater expected artificial impact.",
  "AGU Fall Meeting poster, December 2015, with Evan Jones, John Nielsen-Gammon and John Christy, for 1979-2008. It finds no difference over 1999-2008. No journal version was found.")
C("rec_haus16", "rec_watts15", "Zeke Hausfather",
  "Checked against the pristine U.S. Climate Reference Network nearby, NOAA's adjustments bring ordinary stations closer to the truth, not further.",
  "EVIDENTIAL", "https://doi.org/10.1002/2015GL067640",
  "By comparing nearby pairs of USHCN and USCRN stations, we find that adjustments make both trends and monthly anomalies from USHCN stations much more similar to those of neighboring USCRN stations for the period from 2004 to 2015 when the networks overlap.",
  "Hausfather, Cowtan, Menne (NOAA) and Williams, Geophysical Research Letters, February 2016 (abstract). It doesn't name Watts. The overlap starts in 2004, a fairly flat stretch.")
C("rec_schmidt_rural", "rec_soon", "Gavin Schmidt",
  "Their 'rural' series is a patchwork of Irish, U.S., Arctic and Chinese stations, not a fair sample of rural or long records.",
  "INFERENTIAL", SCHMIDT_SOON,
  "It’s not a good areal sample of the northern hemisphere, it’s not a good sample of rural stations – many of which exist in the rest of Europe, Australia, Southern Africa, South America etc., it’s not a good sample of long stations (again many of which exist elsewhere).",
  "RealClimate, 6 September 2023.")
C("rec_ceres_rural", "rec_schmidt_rural", "CERES team",
  "The rural stations elsewhere have short records, and the long records elsewhere aren't rural, so they can't be used.",
  "EVIDENTIAL", CERES_REPLY,
  "Then in the second part of his statement, he correctly says that there are many long station records outside of the regions we analysed, but he neglects to explain that they are not rural!",
  "Soon, R. Connolly and M. Connolly, 8 September 2023.")
C("rec_schmidt_ocean", "rec_soon", "Gavin Schmidt",
  "If city heat had contaminated the land record, the oceans wouldn't show similar warming, but they do.",
  "INFERENTIAL", SCHMIDT_SOON,
  "If the land data was contaminated by urban heating effects, we wouldn’t see similar warming in the ocean.",
  "The same post, 6 September 2023.")
C("rec_ceres_sst", "rec_schmidt_ocean", "CERES team",
  "Northern sea-surface temperatures and tree-ring and glacier records broadly match their rural-only series, not the urban-blended one.",
  "EVIDENTIAL", CERES_REPLY,
  "Obviously, they are not exactly identical. However, in our opinion, all three of these alternative temperature estimates are broadly similar to our rural-only temperature record.",
  "8 September 2023. They frame it as a reply to Schmidt's 'not representative' charge, but it is the same argument.")

# ---- 5c. Adjustments to the record (2015 - 2018) ----------------------------------
S("rec_adj", "rec", "Christopher Booker",
  "Official records were systematically adjusted to show far more warming than the measured data justify.",
  "EVIDENTIAL", "https://www.telegraph.co.uk/news/earth/environment/globalwarming/11395516/The-fiddling-with-temperature-data-is-the-biggest-science-scandal-ever.html",
  "When future generations look back on the global-warming scare of the past 30 years, nothing will shock them more than the extent to which the official temperature records – on which the entire panic ultimately rested – were systematically “adjusted” to show the Earth as having warmed much more than the actual data justified.",
  "Sunday Telegraph column, 7 February 2015, built on Paul Homewood's checks of stations in Paraguay, South America and the Arctic.")
C("rec_adj_cb", "rec_adj", "Zeke Hausfather",
  "Raw versus adjusted, worldwide: adjustments actually reduce long-term warming, mainly by correcting old ship measurements.",
  "EVIDENTIAL", "https://www.carbonbrief.org/explainer-how-data-adjustments-affect-global-temperature-records/",
  "In fact, over the full period when measurements are available, adjustments actually have the net effect of reducing the amount of long-term warming that the world has experienced.",
  "Carbon Brief, 19 July 2017, naming Booker. It grants that land adjustments add 16% to land warming since 1880, more in the U.S. and Africa.")
S("rec_adj_cherry", "rec_adj_cb", "Zeke Hausfather",
  "The striking single-station cases are cherry-picked; across all stations, as many adjustments cool as warm.",
  "EVIDENTIAL", "https://www.carbonbrief.org/explainer-how-data-adjustments-affect-global-temperature-records/",
  "While much has been made about adjustments to individual land stations that increase warming, these are often extreme cases cherry-picked to make a point.",
  "The same explainer, with NOAA's histogram of adjustments outside the U.S. No skeptic reply to it was found.")
# ---- 6b. Extremes: replies ----------------------------------------------------------
C("doe_pielke", "doe_dessler", "Roger Pielke Jr.",
  "On extreme weather the DOE report is fairly strong and the rebuttal weak: it treats trends nobody has detected as possibly real, and makes false claims.",
  "INFERENTIAL", "https://rogerpielkejr.substack.com/p/science-is-not-team-sport",
  "In my areas of expertise — notably scenarios and extreme weather — the DOE CWG is pretty strong (but could be better) and DK25 is pretty weak.",
  "'Science is Not Team Sport', The Honest Broker, 2 September 2025, the day the review appeared; DK25 is the Dessler-Kopp review. Pielke (AEI) is not a DOE author but defends its extremes chapter. "
  "He objects to the review's line that 'the absence of statistically significant trends in the historical records does not mean that changes are not occurring': "
  "'Actually, that is exactly what the absence of detection means'. Among its 'numerous statements that were simply false' he lists 'that World Weather Attribution was not created with litigation in mind'.")
C("doe_mck_bull", "doe_curry_r", "Ross McKitrick",
  "We have a revised report and answers to the critics, but the court case forbids us to publish them.",
  "EVIDENTIAL", "https://thebulletin.org/2026/10/scientists-say-authors-of-a-controversial-government-climate-report-made-basic-error/",
  "Unfortunately our group was disbanded due to the FACA lawsuit and we were forbidden from publishing a revised version or even our response material",
  "Emailed to the Bulletin of the Atomic Scientists, 20 October 2026. Curry told it: 'Blame the people who brought the lawsuit against the DOE for the lack of response to date.'")
C("doe_curry_r2", "doe_mck_bull", "Andrew Dessler",
  "A revision that just announces it has answered the critics, with no independent review editor, will still be a sham.",
  "NORMATIVE", "https://www.theclimatebrink.com/p/the-fix-is-still-in",
  "If they just release a new report and simply say, “Here it is, we’ve responded to the criticism,” their response will be considered a sham by the scientific community.",
  "The Climate Brink, 12 November 2026.")
C("doe_nasem_pielke", "doe_nasem", "Roger Pielke Jr.",
  "The Academies' report was advocacy: internal emails show it was planned to counter the 'deniers' and back CO2 cuts at EPA.",
  "NORMATIVE", "https://rogerpielkejr.substack.com/p/the-national-academy-of-advocacy",
  "The report was to be submitted to the Environmental Protection Agency (EPA) in support of “federal investment in CO2 reduction” and to counter “a handful of climate deniers” whose work McNutt feared would lead to a rescission of EPA’s Endangerment Finding on greenhouse gases.",
  "The Honest Broker, 1 September 2026, on emails released by Rep. James Comer. It challenges the report's independence, not its trend findings, which no DOE author has answered.")

# ---- 6c. Tropical cyclones (2023 - 2026) --------------------------------------------
C("ext_tc", "r_ext", "Roger Pielke Jr.",
  "The IPCC wrongly lists tropical cyclones among extremes with strengthened evidence of human influence; its own chapter claims no attributed trend.",
  "INFERENTIAL", "https://rogerpielkejr.substack.com/p/misinformation-in-the-ipcc",
  "And Ch.11 makes no claims of attribution of trends, which makes sense given the low confidence judgement.",
  "'Misinformation in the IPCC', The Honest Broker, 29 March 2023, on the sentence after A.3 that evidence of changes in 'heatwaves, heavy precipitation, droughts, and tropical cyclones' has strengthened. He praises Working Group 1's extremes work overall.")
S("ext_tc_ipcc", "ext_tc", "IPCC",
  "Confidence in long-term trends in how often tropical cyclones occur is low.",
  "AUTHORITY", IPCC_SPM,
  "There is low confidence in long-term (multi-decadal to centennial) trends in the frequency of all-category tropical cyclones.",
  "Statement A.3.4, August 2021, quoted by Pielke. The same paragraph says a rise in the share of major (Category 3-5) cyclones is 'likely' and not explained by natural variability alone (medium confidence).")
C("ext_tc_nasem", "ext_tc", "National Academies",
  "Decades of data show human-caused warming changing how often and how hard several extremes strike, hurricanes included.",
  "AUTHORITY", "https://www.nationalacademies.org/news/the-science-of-extreme-event-attribution-which-analyzes-climate-change-s-influence-on-specific-weather-events-has-advanced-but-challenges-remain",
  "human-caused climate change is altering the frequency and intensity of several types of extreme weather events",
  "News release for 'Attribution of Extreme Weather and Climate Events and Their Impacts', 15 July 2026. The sentence goes on 'such as hurricanes, record-breaking heat waves, and extreme rainfall.' It doesn't name Pielke.")
C("ext_tc_pielke26", "ext_tc_nasem", "Roger Pielke Jr.",
  "The Academies claim causal effects on floods and hurricane winds that the IPCC hasn't even detected as trends.",
  "INFERENTIAL", "https://rogerpielkejr.substack.com/p/climate-change-is-making-us-stupid",
  "Given that the IPCC has not claimed to have achieved detection for flooding, snowfall, or tropical cyclone maximum wind speeds, I found it odd that “climate change” was claimed to have such a large causal effect on these individual events, given also that the IPCC definition of “climate change” does not characterize it as a causal agent.",
  "'Climate Change is Making Us Stupid', The Honest Broker, 21 August 2026, naming the July 2026 report.")

# ---- 6d. Has a signal emerged? (2023 - 2025) ------------------------------------------
C("ext_emerge", "r_ext", "Roger Pielke Jr.",
  "By the IPCC's own table, a climate-change signal hasn't emerged for floods, droughts, storms or tropical cyclones; only heat clearly has.",
  "AUTHORITY", "https://rogerpielkejr.substack.com/p/what-the-ipcc-actually-says-about",
  "The IPCC has concluded that a signal of climate change has not yet emerged beyond natural variability for the following phenomena:",
  "'What the IPCC Actually Says About Extreme Weather', The Honest Broker, 19 July 2023, on AR6 Table 12.12. He grants that heat and cold extremes have emerged, and adds 'just because a signal has not been detected, that does not mean that changes are not happening.'")
S("ext_emerge_doe", "ext_emerge", "DOE Climate Working Group",
  "From that table: most changes in extreme weather can't yet be attributed to human influence.",
  "INFERENTIAL", DOE_REPORT,
  "Table 8.1 makes the related point that it is not currently possible to attribute changes in most extreme weather types to human influences.",
  "Section 8.5, July 2025. Table 8.1 reproduces the first column of IPCC Table 12.12.")
C("ext_emerge_dessler", "ext_emerge_doe", "Andrew Dessler",
  "That confuses emergence with detection: many trends are detected and pinned on humans long before they 'emerge' beyond natural variability.",
  "DEFINITIONAL", "https://www.theclimatebrink.com/p/is-this-the-most-embarrassing-error",
  "Many parameters have trends that have been detected and attributed to human activities (Chapter 11) but have not yet changed so much that they have emerged (Chapter 12).",
  "The Climate Brink, 2 October 2025. He later corrected his own worked example.")
C("ext_emerge_bunk", "ext_emerge_dessler", "Roger Pielke Jr.",
  "Dessler made up his own definition of emergence; the IPCC's makes emergence of a past signal the same as detecting it.",
  "DEFINITIONAL", "https://rogerpielkejr.substack.com/p/bunk-from-the-brink",
  "Dessler presents a definition of the time of emergence of a climate signal that is completely at odds with the definition used by the Intergovernmental Panel on Climate Change (IPCC).",
  "'Bunk from the Brink', The Honest Broker, 2 October 2025, the same day. He would reword the DOE line to say most changes can't be detected or attributed 'with high confidence'.")
C("ext_emerge_cla", "ext_emerge_bunk", "Andrew Dessler",
  "A coordinating lead author of the IPCC's emergence chapter confirmed my reading.",
  "AUTHORITY", "https://www.theclimatebrink.com/p/is-this-the-most-embarrassing-error",
  "Prior to writing this, I talked to one of the coordinating lead authors of Chap. 12 and he confirmed my interpretation.",
  "An update to his 2 October 2025 post. The author isn't named there.")
C("ext_emerge_attp", "ext_emerge_bunk", "Ken Rice",
  "Emergence is a stricter test: a trend can be detected and pinned on humans before it has emerged.",
  "DEFINITIONAL", "https://andthentheresphysics.wordpress.com/2025/10/04/emergence-vs-detection-attribution/",
  "You can detect a trend and attribute a human influence before the signal has emerged.",
  "...and Then There's Physics, 4 October 2025. Pielke replied in the comments; Rice accepted his correction on the formal definition but kept this point.")
S("ext_heat", "r_ext", "IPCC",
  "Hot extremes have become more frequent and intense over most land since the 1950s, with humans the main driver.",
  "EVIDENTIAL", IPCC_SPM,
  "It is virtually certain that hot extremes (including heatwaves) have become more frequent and more intense across most land regions since the 1950s",
  "Statement A.3.1, August 2021: 'with high confidence that human-induced climate change is the main driver of these changes.' Pielke (ext_emerge) concedes heat.")

# ---- 6e. Disaster losses (2020 - 2025) ---------------------------------------------
C("ext_loss", "r_ext", "Roger Pielke Jr.",
  "Adjusted for growth in wealth and population, 54 studies find little sign that disaster losses have risen because of human-caused warming.",
  "EVIDENTIAL", "https://doi.org/10.1080/17477891.2020.1800440",
  "finds little evidence to support claims that any part of the overall increase in global economic losses documented on climate time scales is attributable to human-caused changes in climate",
  "'Economic normalisation of disaster losses 1998–2020', Environmental Hazards, online August 2020 (abstract). Losses measure impacts, not the weather itself; Pielke himself warns 'To understand trends in climate, look at climate data, not economic data.'")
C("ext_loss_otto", "ext_loss", "Clarke & Otto",
  "Attribution studies tie real damage to warming: in the North Atlantic, climate change amplified rain from storms that did half a trillion dollars of harm.",
  "EVIDENTIAL", "https://doi.org/10.1088/2752-5295/ac6e7d",
  "In the North Atlantic basin, climate change amplified the rainfall of events that, combined, caused half a trillion USD in damages.",
  "Ben Clarke and Friederike Otto (co-founder of World Weather Attribution) with Stuart-Smith and Harrington, Environmental Research: Climate, June 2022 (abstract). It grants that 'severe droughts in many parts of the world are not attributable to climate change'.")
C("ext_loss_will", "ext_loss", "Hugh Willoughby",
  "Normalized U.S. hurricane damage has risen about 1% a year since 1900, contradicting the studies that found no trend.",
  "EVIDENTIAL", "https://doi.org/10.1175/JAMC-D-24-0047.1",
  "These results contradict the previously published work that introduced normalization and found zero trend in normalized damage but are consistent with physical reasoning and modeling studies.",
  "Willoughby, Hernandez and Pinnock, Journal of Applied Meteorology and Climatology, December 2024. The abstract allows that 'causes besides AGW may contribute'.")
C("ext_loss_icat", "ext_loss_will", "Roger Pielke Jr.",
  "That result rests on a flawed insurance-industry loss dataset that should never have been used.",
  "EVIDENTIAL", "https://doi.org/10.1175/JAMC-D-24-0222.1",
  "The uncritical use of the time series has led to erroneous conclusions published in the peer-reviewed literature which then were repeated in important climate science assessments.",
  "'Do Not Use the ICAT Hurricane Loss Dataset', same journal, April 2025 (abstract).")
C("ext_loss_will2", "ext_loss_icat", "Hugh Willoughby",
  "Redone with Pielke's preferred data, U.S. hurricane damage still grows faster than the economy, and damaging storms are more frequent.",
  "EVIDENTIAL", "https://doi.org/10.1175/JAMC-D-24-0236.1",
  "Thus, the increase in U.S. TC damage is sufficiently robust to survive the shortcomings of both datasets.",
  "'Reply to Pielke (2025)', same issue, April 2025. It grants that the 0.6% a year rise on Pielke's dataset 'is not statistically significant'.")

# ---- 7. Observed sensitivity (2018 - 2025) -----------------------------------------
C("ecs_lc", "r_ecs", "Nic Lewis",
  "Measured warming and ocean heat uptake imply doubling CO2 warms only about 1.5-1.8°C; most models' high values don't fit the record.",
  "EVIDENTIAL", "https://doi.org/10.1175/JCLI-D-17-0667.1",
  "These results imply that high ECS and TCR values derived from a majority of CMIP5 climate models are inconsistent with observed warming during the historical period.",
  "Lewis and Judith Curry, Journal of Climate, 2018 (abstract): an 'energy budget' estimate, median 1.50°C (5-95% up to 3.1°C). It predates the AR6 figure; its target is the models' higher values.")
C("ecs_andrews", "ecs_lc", "Timothy Andrews",
  "Recent warming had an unusual sea-surface pattern that made feedbacks temporarily stabilising, so energy-budget estimates come out too low.",
  "INFERENTIAL", "https://doi.org/10.1029/2018GL078887",
  "this implies that existing constraints on EffCS from historical energy budget variations give values that are too low and overly constrained, particularly at the upper end.",
  "Andrews, Gregory, Paynter, Mauritsen, Armour et al. (Met Office Hadley Centre), Geophysical Research Letters, August 2018 (abstract). It cites Lewis & Curry 2018 and rests on atmosphere models driven by observed sea temperatures.")
C("ecs_lm", "ecs_andrews", "Nic Lewis",
  "That extra 'pattern effect' depends on which sea-temperature record drives the models; with the HadISST1 record it largely disappears.",
  "EVIDENTIAL", "https://doi.org/10.1175/JCLI-D-19-0941.1",
  "whether such an unforced historical pattern effect is found depends on the underlying SST dataset used.",
  "Lewis and Thorsten Mauritsen (a co-author of Andrews 2018), Journal of Climate, January 2021 (abstract).")
C("ecs_andrews22", "ecs_lm", "Timothy Andrews",
  "Across 14 models the finding holds with either sea-temperature record, though it is weaker with HadISST1.",
  "EVIDENTIAL", "https://doi.org/10.1029/2022JD036675",
  "We show that these conclusions are not strongly dependent on the Atmospheric Model Intercomparison Project (AMIP) II SST data set used to force the AGCMs",
  "Andrews, Bodas-Salcedo, Gregory, Dong, Armour et al., JGR Atmospheres, September 2022 (abstract). It grants the effect 'may be waning post 2014'.")
C("ecs_sherwood", "ecs_lc", "Steven Sherwood",
  "Weighing physics, the historical record and past climates together, sensitivity below 2°C fits none of them; likely 2.6-3.9°C.",
  "INFERENTIAL", "https://doi.org/10.1029/2019RG000678",
  "value lower than 2 K is difficult to reconcile with any of the three lines of evidence.",
  "Sherwood, Webb, Annan, Armour, Forster, Hargreaves et al. (25 authors, the World Climate Research Programme assessment), Reviews of Geophysics, 2020 (abstract). It shaped the AR6 range.")
C("ecs_lewis22", "ecs_sherwood", "Nic Lewis",
  "Redone with objective statistics, corrected likelihoods and updated inputs, the same evidence gives a median of 2.16°C, likely 1.75-2.7°C.",
  "INFERENTIAL", "https://doi.org/10.1007/s00382-022-06468-x",
  "The resulting estimates of long-term climate sensitivity are much lower and better constrained",
  "Climate Dynamics, September 2022 (abstract), using Sherwood et al.'s own equations.")
C("ecs_sf24", "ecs_lewis22", "Steven Sherwood",
  "Lewis's 'errors' are differences of opinion; his lower number comes from selective use of evidence, chiefly dismissing a large pattern effect.",
  "INFERENTIAL", "https://doi.org/10.5194/acp-24-2679-2024",
  "the reduction and narrowing of the ECS probability density function (PDF) resulted from a selective use of evidence",
  "Sherwood and Chris Forest, opinion, Atmospheric Chemistry and Physics, February 2024. The claimed errors 'were acknowledged to have little effect on the outcome'.")
C("ecs_lewis25", "ecs_sf24", "Nic Lewis",
  "His study didn't rule out high sensitivity, and the errors he found were real; model uncertainties more likely mean current estimates are too high.",
  "INFERENTIAL", "https://egusphere.copernicus.org/preprints/2025/egusphere-2025-1179/",
  "contrary to SF24's claims, L22 did not rule out a high ECS level based on historical evidence, and did identify and correct errors in Sherwood et al. (2020)",
  "A comment posted March 2025, published in ACP in August 2025 (doi 10.5194/acp-25-8821-2025).")
C("ecs_sherwood25", "ecs_lewis25", "Steven Sherwood",
  "The lower number comes from a one-sided reading of evidence, and the narrower range from a prior few scientists accept.",
  "INFERENTIAL", "https://egusphere.copernicus.org/preprints/2025/egusphere-2025-1179/",
  "the reduction seems to be due to L22's one-sided re-interpretation of evidence and its narrowing due mainly to the use of a prior that is not well accepted by the broader community",
  "Community comment, 9 May 2025, on Lewis's preprint. He grants 'SF24's discussion of L22 was very cursory'.")
C("ecs_lewis25b", "ecs_sherwood25", "Nic Lewis",
  "Backwards: his prior made the range wider and higher, and about 40% of the cut came from method fixes, not reinterpreted evidence.",
  "INFERENTIAL", "https://egusphere.copernicus.org/preprints/2025/egusphere-2025-1179/",
  "The assertion that L22's narrowing of the ECS range was due mainly to the use of a prior that is not well accepted by the broader community is actually the opposite of the true effect of the computed Jeffrey's prior used in L22.",
  "Author reply, 28 May 2025. He grants that correcting the likelihood errors 'did not have a major effect on the ECS range'.")
C("ecs_hansen", "r_ecs", "James Hansen",
  "Ice-age evidence shows the climate is more sensitive than the IPCC says: about 4.8°C for doubled CO2.",
  "EVIDENTIAL", "https://doi.org/10.1093/oxfclm/kgad008",
  "which is 4.8°C ± 1.2°C for doubled CO2",
  "Hansen, Sato and 16 others, 'Global warming in the pipeline', Oxford Open Climate Change, November 2023 (abstract). A challenge to the IPCC's number from above.")
C("ecs_mann", "ecs_hansen", "Michael Mann",
  "Read together, past climates (the long Cenozoic cooling, the Pliocene, the Holocene) say today's models have sensitivity about right for the under-3°C warming we face.",
  "INFERENTIAL", "https://michaelmann.net/comments-on-new-article-by-james-hansen/",
  "The collective evidence from the paleoclimate record tells us that climate models have the climate sensitivity (how much warming we can expect for a specified increase in carbon dioxide concentrations) about right, at least for the range of warming we are likely facing (less than 3C/5F given policies already in place).",
  "Michael Mann on his blog, 1 November 2023, answering Hansen et al.'s 'Global warming in the pipeline'; he sets out the past-climate case in his book 'Our Fragile Moment'. "
  "He grants that if greenhouse gases stay high for centuries more warming can come 'as longer-term climate responses kick in'. "
  "His other points against Hansen: ocean heat content rises steadily, so the planet's energy imbalance isn't growing, and surface warming shows no statistically significant acceleration.")
C("ecs_cooper", "ecs_hansen", "Vince Cooper & Kyle Armour",
  "Ice-age cooling was boosted by ice sheets' effect on clouds, which modern warming won't have; allowing for it, sensitivity is lower, about 2.9°C.",
  "INFERENTIAL", "https://www.carbonbrief.org/guest-post-ice-age-analysis-suggests-worst-case-global-warming-is-less-likely/",
  "The result is that modern-day climate sensitivity, as estimated from the LGM, is actually lower than has been reported by studies such as Hansen’s that have not accounted for the unique effect of ice sheets on climate feedbacks.",
  "Carbon Brief guest post, 1 May 2024, on Cooper, Armour et al., Science Advances, April 2024. No reply from Hansen was found.")

# ---- 8. Is CO2's effect saturated? (1998 - 2024) -----------------------------------
C("sat", "r_ecs", "Heinz Hug",
  "Lab measurements show CO2's main absorption band is nearly saturated: doubling CO2 traps about 80 times less extra heat than the IPCC says.",
  "EVIDENTIAL", "https://www.john-daly.com/artifact.htm",
  "This is roughly 80 times less than IPCC's radiative forcing.",
  "'The Climate Catastrophe - A Spectroscopic Artifact?', a German chemist's paper on John Daly's skeptic site, July 1998. It predates AR6 and targets the IPCC's earlier forcing figure.")
S("sat_hague", "sat", "Lindzen, Happer & Koonin",
  "CO2 is now heavily saturated, so even doubling it would cause little warming.",
  "INFERENTIAL", "https://mma.prnewswire.com/media/2390540/Lindzen_Happer_Koonin_Court_of_Appeal_The_Hague.pdf",
  "We could double atmospheric CO2 to 840 ppm and have little warming effect.",
  "Expert opinion for the Hague Court of Appeals in Shell v. Milieudefensie, 30 November 2023. Unlike Hug, Happer's own calculation (van Wijngaarden & Happer, 2020) puts doubling's forcing at about 3 W/m2, close to mainstream values, and clear-sky warming at 1.4-2.3°C.")
C("sat_harries", "sat", "John Harries",
  "Satellites measuring Earth's outgoing heat in 1970 and 1997 show the greenhouse effect grew, with CO2's fingerprint in the spectrum.",
  "EVIDENTIAL", "https://doi.org/10.1038/35066553",
  "Our results provide direct experimental evidence for a significant increase in the Earth's greenhouse effect that is consistent with concerns over radiative forcing of climate.",
  "Harries, Brindley, Sagoo and Bantges, Nature, March 2001 (abstract). It measures the added heat-trapping, not the warming that follows. No skeptic reply was found.")
S("sat_feldman", "sat_harries", "Daniel Feldman",
  "Measured at the ground in Oklahoma and Alaska, the heat CO2 sends down rose 0.2 W/m2 a decade over 2000-2010, as theory predicts.",
  "EVIDENTIAL", "https://doi.org/10.1038/nature14240",
  "These results confirm theoretical predictions of the atmospheric greenhouse effect due to anthropogenic emissions",
  "Feldman, Collins, Gero, Torn, Mlawer and Shippert, Nature, February 2015 (abstract). No skeptic reply was found.")
S("sat_ragh", "sat_harries", "Shiv Priyam Raghuraman",
  "Satellites over 2003-2021 show less heat escaping in exactly CO2's, methane's and nitrous oxide's absorption bands.",
  "EVIDENTIAL", "https://doi.org/10.1029/2023GL103947",
  "display decreases in outgoing longwave radiation (OLR) in the CO2, CH4, and N2O absorption bands",
  "Raghuraman, Paynter, Ramaswamy et al. (Princeton, NOAA GFDL), Geophysical Research Letters, December 2023 (abstract).")
C("sat_rc", "sat", "Spencer Weart",
  "Even if the lower air were saturated, more CO2 would still warm: heat escapes from the thin upper air, which isn't saturated.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2007/06/a-saturated-gassy-argument/",
  "adding carbon dioxide will make the greenhouse effect stronger regardless of saturation in the lower atmosphere.",
  "'A Saturated Gassy Argument', RealClimate, June 2007, with Raymond Pierrehumbert. It answers the argument as a type, tracing it to Ångström in 1900; it doesn't name Hug.")
C("sat_pierre", "sat", "Raymond Pierrehumbert",
  "CO2 isn't saturated: modern spectroscopy shows extra CO2 absorbs more in the edges of its main band.",
  "EVIDENTIAL", "https://geosci.uchicago.edu/~rtp1/papers/PhysTodayRT2011.pdf",
  "First, modern spectroscopy shows that CO2 is nowhere near being saturated.",
  "'Infrared radiation and planetary temperature', Physics Today, January 2011 (author's copy).")
C("sat_keeling", "sat_hague", "Ralph Keeling",
  "Band saturation does make each extra bit of CO2 a bit less potent, but there's no hard stop, and it's already built into climate estimates.",
  "INFERENTIAL", "https://science.feedback.org/how-co2-warms-earth-through-greenhouse-effect-why-co2-not-saturated-earth-atmosphere/",
  "But there is no hard stop, and this saturation effect, which is well understood, is built into our understanding of climate change.",
  "Science Feedback review, 14 May 2024, of a 2024 article making the same argument; it doesn't name Happer.")

# ---- 9. Was the Middle Ages as warm? The hockey stick (2003 - 2019) ----------------
C("hs", "root", "Soon & Baliunas",
  "Today's warmth isn't unusual: the 20th century was neither the warmest nor the most extreme of the past 1,000 years.",
  "SUBDEBATE", "https://spaceflightnow.com/news/n0304/05climate/",
  "the 20th century is neither the warmest century nor the century with the most extreme weather of the past 1000 years",
  "Harvard-Smithsonian Center for Astrophysics press release, 31 March 2003, on Willie Soon and Sallie Baliunas's review of over 200 proxy studies (Climate Research, January 2003). The release makes no claim about what caused recent warming; the implication that it may be natural is the reason it was argued over.")
S("hs_ar5", "hs", "IPCC",
  "Some regions were as warm in medieval times as in the late 20th century, though not all at the same time.",
  "AUTHORITY", "https://www.climatechange2013.org/images/report/WG1AR5_SPM_FINAL.pdf",
  "Continental-scale surface temperature reconstructions show, with high confidence, multi-decadal periods during the Medieval Climate Anomaly (year 950 to 1250) that were in some regions as warm as in the late 20th century.",
  "AR5 Working Group I, statement B.1, September 2013: a partial concession. The next sentence says these warm periods 'did not occur as coherently across regions as the warming in the late 20th century'.")
C("hs_mann03", "hs", "Michael Mann",
  "A warm period must be warm everywhere at once; Soon and Baliunas counted any 50-year warm, wet or dry spell across five centuries.",
  "INFERENTIAL", "https://meteor.geol.iastate.edu/gccourse/history/paleoclimate/eosmann2003.pdf",
  "In a similar vein, the specification of a warm period requires that warm anomalies in different regions should be synchronous, and not merely required to occur during any 50-year period within a very broad interval in time, such as AD 800–1300, as in SB03.",
  "Mann and 12 co-authors, Eos, July 2003, answering Soon and Baliunas by name; they hold late-20th-century warmth was unprecedented in at least a millennium.")
S("hs_mm03", "hs", "McIntyre & McKitrick",
  "Mann's hockey stick rests on flawed data; redone with corrected data, the early 1400s come out warmer than any time in the 20th century.",
  "EVIDENTIAL", "https://doi.org/10.1260/095830503322793632",
  "The major finding is that the values in the early 15th century exceed any values in the 20th century.",
  "Stephen McIntyre (a mining consultant) and Ross McKitrick (an economist), Energy & Environment, November 2003 (abstract).")
S("hs_mm05", "hs_mm03", "McIntyre & McKitrick",
  "Mann's statistical method makes hockey sticks even out of random noise, and his 15th-century result isn't statistically significant.",
  "EVIDENTIAL", "https://doi.org/10.1029/2004GL021750",
  "Their method, when tested on persistent red noise, nearly always produces a hockey stick shaped first principal component (PC1) and overstates the first eigenvalue.",
  "Geophysical Research Letters, February 2005 (abstract).")
S("hs_nrc_pc", "hs_mm05", "National Research Council",
  "The National Academies' panel agreed the method can manufacture a spurious trend.",
  "AUTHORITY", "https://www.nationalacademies.org/read/11676/chapter/12",
  "McIntyre and McKitrick (2003) demonstrated that under some conditions the leading principal component can exhibit a spurious trendlike appearance, which could then lead to a spurious trend in the proxy-based reconstruction.",
  "'Surface Temperature Reconstructions for the Last 2,000 Years', June 2006, chapter 9, a panel chaired by Gerald North at Congress's request. The same report backs the main conclusion (hs_nrc).")
C("hs_nrc", "hs_mm03", "National Research Council",
  "Even so, it's plausible the late 20th century was the Northern Hemisphere's warmest in a thousand years, and highly confident for 400 years.",
  "AUTHORITY", "https://www.nationalacademies.org/read/11676/chapter/2",
  "the committee finds it plausible that the Northern Hemisphere was warmer during the last few decades of the 20th century than during any comparable period over the preceding millennium.",
  "Summary, June 2006. 'Less confidence' for AD 900-1600, and 'even less' in the claim that the 1990s were the warmest decade in a millennium. It says reconstructions are not the main evidence for human attribution.")
C("hs_wa", "hs_mm03", "Eugene Wahl & Caspar Ammann",
  "Rebuilt with or without the disputed methods, Mann's reconstruction holds; the warmer-1400s 'correction' has no statistical or climatological merit.",
  "EVIDENTIAL", "https://projects.ral.ucar.edu/rc4a/millennium/refs/Wahl_ClimChange2007.pdf",
  "Also, recent “corrections” to the Mann et al. reconstruction that suggest 15th century temperatures could have been as high as those of the late-20th century are shown to be without statistical and climatological merit.",
  "Climatic Change, August 2007. Ammann (NCAR) co-authored Mann et al. 2003.")
C("hs_mcintyre08", "hs_wa", "Steve McIntyre",
  "Wahl and Ammann's own table confirms our point: the reconstruction's 1400s step fails a standard verification test.",
  "EVIDENTIAL", "https://climateaudit.org/wp-content/uploads/2008/09/mcintyre.2008.erice.pdf",
  "Wahl and Ammann (2007) Table 1S confirmed our findings, reporting a verification r2 score of 0.018 for the AD1400 step.",
  "World Federation of Scientists, Erice, August 2008. No reply from Wahl or Ammann was found.")
C("hs_pages", "hs", "PAGES 2k Consortium",
  "Across 2,000 years of records there were no worldwide warm or cold epochs; only recent warming hit almost everywhere at once.",
  "EVIDENTIAL", "https://doi.org/10.1038/s41586-019-1401-2",
  "Here we use global palaeoclimate reconstructions for the past 2,000 years, and find no evidence for preindustrial globally coherent cold and warm epochs.",
  "Neukom, Steiger, Gómez-Navarro, Wang and Werner, Nature, July 2019 (abstract): the warmest period of the two millennia was the 20th century for over 98% of the globe.")
C("hs_hamlin", "hs_pages", "Larry Hamlin",
  "The study tries to deny a worldwide Medieval Warm Period and Little Ice Age that hundreds of studies support.",
  "INFERENTIAL", "https://wattsupwiththat.com/2019/07/28/anti-science-l-a-times-hypes-propaganda-denying-global-wide-medieval-warm-period-and-little-ice-age/",
  "This climate alarmist propaganda Times article cites a new “study” that ridiculously attempts to deny these clearly established warm and cool periods in our past.",
  "Guest essay on Watts Up With That, 28 July 2019. No peer-reviewed skeptic reply to Neukom et al. was found.")

# ---- 10. Did warming stop after 1998? The pause (2013 - 2025) ----------------------
C("pz", "root", "Judith Curry",
  "Surface warming has stalled for 16 years; if natural variability caused the pause, it may also explain much of the 1975-2000 warming.",
  "SUBDEBATE", "https://www.govinfo.gov/content/pkg/CHRG-113shrg97581/html/CHRG-113shrg97581.htm",
  "If the recent hiatus in warming is caused by natural variability, then this raises a question as to what extent the warming between 1975 and 2000 can also be explained by natural climate variability.",
  "Testimony to the Senate Environment and Public Works Committee, 16 January 2014.")
S("pz_ipcc", "pz", "IPCC",
  "Warming over 1998-2012 ran at less than half the rate since 1951.",
  "AUTHORITY", "https://www.climatechange2013.org/images/report/WG1AR5_SPM_FINAL.pdf",
  "As one example, the rate of warming over the past 15 years (1998–2012; 0.05 [–0.05 to 0.15] °C per decade), which begins with a strong El Niño, is smaller than the rate calculated since 1951 (1951–2012; 0.12 [0.08 to 0.14] °C per decade)",
  "AR5 Working Group I, statement B.1, September 2013, a concession. The sentence before warns that short trends 'are very sensitive to the beginning and end dates'.")
C("pz_dessler", "pz", "Andrew Dessler",
  "A flat decade at the surface doesn't mean warming stopped: heat keeps piling up in the ocean.",
  "EVIDENTIAL", "https://www.govinfo.gov/content/pkg/CHRG-113shrg97581/html/CHRG-113shrg97581.htm",
  "Observations show that heat continues to accumulate in the bulk of the ocean, indicating continued warming.",
  "Testimony at the same hearing, 16 January 2014.")
S("pz_trenberth", "pz_dessler", "Kevin Trenberth",
  "The heat went deep: in the last decade about 30% of the ocean's warming happened below 700 metres.",
  "EVIDENTIAL", "https://doi.org/10.1002/grl.50382",
  "In the last decade, about 30% of the warming has occurred below 700 m, contributing significantly to an acceleration of the warming trend.",
  "Balmaseda, Trenberth and Källén, Geophysical Research Letters, May 2013 (abstract), from an ocean reanalysis (observations combined with a model).")
C("pz_curry_ohc", "pz_trenberth", "Judith Curry",
  "The deep-ocean heat comes from a model reanalysis; the actual measurements don't show it.",
  "EVIDENTIAL", "https://judithcurry.com/2014/01/21/ocean-heat-content-uncertainties/",
  "But the bottom line is that there does not seem to be any observational support for this large sequestration of heat in the deep ocean that is shown by the reanalysis.",
  "Climate Etc., 21 January 2014, naming Balmaseda et al. No direct reply was found.")
C("pz_karl", "pz", "Thomas Karl",
  "With corrected ocean data there was no slowdown: warming in 2000-2014 was at least as fast as in the late 20th century.",
  "EVIDENTIAL", "https://doi.org/10.1126/science.aaa5632",
  "the central estimate for the rate of warming during the first 15 years of the 21st century is at least as great as the last half of the 20th century",
  "Karl et al. (NOAA), Science, June 2015 (abstract). The main change corrects ship and buoy sea-surface readings. It is the paper in the record subdebate's 'whistleblower' story.")
C("pz_michaels", "pz_karl", "Patrick Michaels",
  "NOAA raised accurate buoy readings to match worse ship readings, which is bound to create a warming trend as buoys multiply.",
  "INFERENTIAL", "https://judithcurry.com/2015/06/04/has-noaa-busted-the-pause-in-global-warming/",
  "Adjusting good data upwards to match bad data seems questionable, and the fact that the buoy network becomes increasingly dense in the last two decades means that this adjustment must put a warming trend in the data.",
  "Michaels, Richard Lindzen and Paul Knappenberger (Cato Institute), on Curry's blog, 4 June 2015.")
C("pz_haus", "pz_michaels", "Zeke Hausfather",
  "Checked against buoy-only, Argo float and satellite records, NOAA's corrected ocean data hold up; the older datasets ran cold.",
  "EVIDENTIAL", "https://doi.org/10.1126/sciadv.1601207",
  "We show that ERSST version 4 trends generally agree with largely independent, near-global, and instrumentally homogeneous SST measurements from floating buoys, Argo floats, and radiometer-based satellite measurements that have been developed and deployed during the past two decades.",
  "Hausfather, Cowtan, Clarke, Jacobs, Richardson and Rohde, Science Advances, January 2017 (abstract).")
C("pz_wh_spec", "pz_karl", "David Whitehouse",
  "Hausfather's new check only erases the pause thanks to the 2015-16 El Niño spike, which is already fading.",
  "INFERENTIAL", "https://spectator.com/article/the-death-of-the-global-warming-pause-has-been-greatly-exaggerated/",
  "This means that their case rests on the El Nino temperature increase and will be destroyed when the El Nino subsides, as it is currently doing.",
  "The Spectator, 6 January 2017; Whitehouse is the GWPF's science editor. He notes the IPCC's view that most warming since the 1950s is human-caused, without disputing it.")
C("pz_fyfe", "pz_karl", "John Fyfe",
  "The early-2000s slowdown was real; claims that it was overstated or unsupported by observations are wrong.",
  "EVIDENTIAL", "https://ideas.repec.org/a/nat/natcli/v6y2016i3d10.1038_nclimate2938.html",
  "The evidence presented here contradicts these claims.",
  "Fyfe et al., Nature Climate Change, February 2016, with Mann, Santer and Hawkins among 11 authors. The claims it answers: that the slowdown 'has been overstated, lacks sound scientific basis, or is unsupported by observations.' They accept human-caused warming; their point is a temporary slowdown.")
C("pz_rahm", "pz_fyfe", "Stefan Rahmstorf",
  "No statistically significant slowdown came before the 2014-2016 record years; the data fit a steady warming trend since the 1970s.",
  "EVIDENTIAL", "https://doi.org/10.1088/1748-9326/aa6825",
  "We show that this recent streak of record heat does not in itself provide statistical evidence for an acceleration of global warming, nor was it preceded by a ‘slowdown period’ with a significantly reduced rate of warming.",
  "Rahmstorf, Foster and Cahill, Environmental Research Letters, April 2017 (abstract).")
C("pz_rec16", "pz", "NASA",
  "Warming continued: 2016 was the third record-warm year in a row.",
  "EVIDENTIAL", "https://www.nasa.gov/news-release/nasa-noaa-data-show-2016-warmest-year-on-record-globally/",
  "This makes 2016 the third year in a row to set a new record for global average surface temperatures.",
  "NASA/NOAA, 18 January 2017. NASA estimated El Niño added 0.12°C to 2016.")
C("pz_wh16", "pz_rec16", "David Whitehouse",
  "Take out the El Niño boost the Met Office estimates and 2016 is no record, just level with the previous 15 years.",
  "INFERENTIAL", "https://wattsupwiththat.com/2017/01/19/2016-global-temperature-the-pause-never-went-away/",
  "In other words, using the Met Office’s 0.2°C El Nino (ENSO) correction 2016 has not been a record warm year but statistically in the same region as the previous 15 years.",
  "GWPF essay reposted on WUWT, 19 January 2017. It quotes Gavin Schmidt's reply: 'In ENSO corrected data-sets 2016 is still record warm.'")
C("pz_rec23", "pz", "NASA",
  "Warming hasn't stalled: 2023 was the warmest year on record.",
  "EVIDENTIAL", "https://www.nasa.gov/news-release/nasa-analysis-confirms-2023-as-warmest-year-on-record/",
  "Earth’s average surface temperature in 2023 was the warmest on record, according to an analysis by NASA.",
  "NASA, 12 January 2024. El Niño set in from May 2023.")
S("pz_wmo24", "pz_rec23", "World Meteorological Organization",
  "2024 was warmer still, and the last ten years are the ten warmest on record.",
  "EVIDENTIAL", "https://wmo.int/news/media-centre/wmo-confirms-2024-warmest-year-record-about-155degc-above-pre-industrial-level",
  "The past ten years have all been in the Top Ten, in an extraordinary streak of record-breaking temperatures.",
  "WMO, 10 January 2025: 2024 was about 1.55°C above the pre-industrial level.")
C("pz_vinos", "pz_rec23", "Javier Vinós",
  "The 2023 jump was an extraordinary natural event: El Niño, cleaner shipping fuel or decades of rising CO2 can't explain so sudden a spike.",
  "INFERENTIAL", "https://judithcurry.com/2024/07/05/hunga-tonga-volcano-impact-on-record-warming/",
  "Such anomalous warming cannot logically respond to the usual suspects, El Niño, reduced sulfur emissions, or increased CO₂, which have been going on for many decades.",
  "Guest post on Climate Etc., 5 July 2024, blaming water vapour from the January 2022 Hunga Tonga eruption.")
C("pz_aparc", "pz_vinos", "World Meteorological Organization",
  "The 159-scientist Hunga assessment found the eruption did not cause the 2023-24 records; it slightly cooled the surface.",
  "AUTHORITY", "https://wmo.int/media/news/new-report-unveils-global-atmospheric-impacts-of-2022-hunga-volcano-eruption",
  "The report emphasizes that record-high global temperatures in 2023-2024 were not caused by the eruption.",
  "WMO on the APARC/WCRP Hunga report, 19 December 2025: a surface cooling of about 0.05°C.")
C("pz_vinos25", "pz_aparc", "Javier Vinós",
  "Models can't capture what stratospheric eruptions do to circulation, so the report's verdict that Hunga barely mattered doesn't convince.",
  "INFERENTIAL", "https://judithcurry.com/2025/12/29/the-2023-climate-event-revealed-the-greatest-failure-of-climate-science/",
  "the conclusion that the Hunga Tonga eruption had minimal effects on the surface climate is not convincing.",
  "Climate Etc., 29 December 2025, citing the report.")


# ---- 10b. The 'whistleblower' story about Karl 2015 (2017 - 2018), under pz_karl -----
C("rec_rose", "pz_karl", "David Rose",
  "NOAA rushed out a landmark paper that exaggerated global warming, timed to influence the Paris climate agreement.",
  "EVIDENTIAL", "https://science.house.gov/2017/2/exposed-how-world-leaders-were-duped-investing-billions-over-manipulated-global",
  "The Mail on Sunday today reveals astonishing evidence that the organisation that is the world’s leading source of climate data rushed to publish a landmark paper that exaggerated global warming and was timed to influence the historic Paris Agreement on climate change.",
  "Mail on Sunday, 5 February 2017, on Karl et al. (Science, 2015; see the pause). Reposted by the House Science Committee majority on 6 February 2017.")
S("rec_rose_bates", "rec_rose", "John Bates",
  "The lead author kept pushing for choices that maximised warming and minimised documentation.",
  "INFERENTIAL", "https://judithcurry.com/2017/02/04/climate-scientists-versus-climate-data/",
  "So, in every aspect of the preparation and release of the datasets leading into K15, we find Tom Karl’s thumb on the scale pushing for, and often insisting on, decisions that maximize warming and minimize documentation.",
  "Bates, a retired NOAA principal scientist, on Climate Etc., 4 February 2017. Most of the post is about archiving and process rules.")
C("rec_rose_cb", "rec_rose", "Zeke Hausfather",
  "NOAA's new figures are confirmed by independent buoys, satellites and Argo floats, and other groups get the same results.",
  "EVIDENTIAL", "https://www.carbonbrief.org/factcheck-mail-sundays-astonishing-evidence-global-temperature-rise/",
  "What he fails to mention is that the new NOAA results have been validated by independent data from satellites, buoys and Argo floats and that many other independent groups, including Berkeley Earth and the UK’s Met Office Hadley Centre, get effectively the same results.",
  "Carbon Brief, 5 February 2017. He works at Berkeley Earth; the check he cites is pz_haus, in the pause.")
C("rec_rose_bates2", "rec_rose", "John Bates",
  "The whistleblower himself: the issue was not tampering with data but rushing out a paper without full disclosure.",
  "NORMATIVE", "https://www.eenews.net/articles/whistleblower-says-protocol-was-breached-but-no-data-fraud/",
  "The issue here is not an issue of tampering with data, but rather really of timing of a release of a paper",
  "Interview with E&E News, 7 February 2017.")
C("rec_rose_ipso", "rec_rose", "IPSO",
  "The UK press regulator ruled the story went much further than Bates's concerns and wrongly implied the authors were dishonest.",
  "AUTHORITY", "https://www.ipso.co.uk/rulings/18693-17/",
  "The Committee said that this went “much further” than the concerns Dr Bates had expressed, and implied (as he had not) that the authors of the papers had acted dishonestly.",
  "The Independent Press Standards Organisation upheld a complaint on 7 July 2017. This page is its April 2018 ruling on follow-up pieces, which recounts that finding; it upheld the 'held back' and Paris-timing claims as fairly attributed to Bates.")

# ===== Third research round, 2026-11-22 ==========================================
# ---- 7b. Clouds and feedbacks (2001 - 2025), under r_ecs -----------------------------
# answers r_ecs (IPCC, Aug 2021): the iris
C("cf_iris", "r_ecs", "Richard Lindzen",
  "Tropical high clouds shrink as the sea warms, letting more heat escape: a negative feedback that would cancel the models' amplifying feedbacks.",
  "EVIDENTIAL", "https://www.atmosp.physics.utoronto.ca/~dbj/PHY392/lindzen_etal2001_iris.pdf",
  "which if correct, would more than cancel all the positive feedbacks in the more sensitive current climate models.",
  "Lindzen, Ming-Dah Chou and Arthur Hou (NASA Goddard), 'Does the Earth Have an Adaptive Infrared Iris?', Bulletin of the American Meteorological Society, March 2001 (doi 10.1175/1520-0477(2001)082<0417:DTEHAA>2.3.CO;2). From 20 months of satellite data over the western Pacific: high-cloud area fell about 22% per °C of sea warming. It predates AR6 but targets the models' sensitivity. The abstract hedges: 'which if correct'.")
# answers cf_iris (Lindzen et al., Mar 2001)
C("cf_iris_fu", "cf_iris", "Qiang Fu",
  "Lindzen's model overstates the feedback: the water-vapour part by at least 60%, and the high-cloud part is small.",
  "INFERENTIAL", "https://acp.copernicus.org/articles/2/31/2002/",
  "We argue that the water vapor feedback is overestimated in Lindzen et al. (2001) by at least 60%, and that the high cloud feedback is small.",
  "Fu, Marcia Baker and Dennis Hartmann (University of Washington), Atmospheric Chemistry and Physics, January 2002. A partial concession: with their parameters the feedback is still negative, -0.15 to -0.51, against Lindzen's -0.45 to -1.03.")
# answers cf_iris (Lindzen et al., Mar 2001)
C("cf_iris_hm", "cf_iris", "Dennis Hartmann",
  "The cloud-temperature link is an artefact: clouds shifting to and from the cooler subtropics, not anvil clouds shrinking over warmer seas.",
  "EVIDENTIAL", "https://courses.seas.harvard.edu/climate/eli/Courses/global-change-debates/Sources/Iris-effect/more/hartmann-michelsen-BAMS-2002.pdf",
  "The explanation for the correspondence between cloud-weighted SST and cloud area is thus a shift in the latitude or longitude of the cloudiness",
  "Hartmann and Marc Michelsen, 'No Evidence for Iris', Bulletin of the AMS, February 2002, using Lindzen's own cloud data. They say the variations come mostly from weather systems reaching in from mid-latitudes. (Course copy at Harvard.)")
# answers cf_iris_hm (Hartmann & Michelsen, Feb 2002)
C("cf_iris_lch", "cf_iris_hm", "Richard Lindzen",
  "Wrong: the effect gets stronger, not weaker, when the region is narrowed away from the mid-latitude storms, so these are convective clouds.",
  "EVIDENTIAL", "https://courses.seas.harvard.edu/climate/eli/Courses/global-change-debates/Sources/Iris-effect/more/lindzen-et-al-BAMS-2002.pdf",
  "This supports the view that we are looking at cirrus associated with convection rather than stratiform clouds associated with penetrating midlatitude systems.",
  "Lindzen, Chou and Hou, 'Comment on \"No Evidence for Iris\"', Bulletin of the AMS, September 2002: the correlation is -0.348 for 25°S-25°N against -0.301 for 30°S-30°N. Hartmann and Michelsen's reply in the same issue says the correlation follows from how Lindzen's 'cloud-weighted SST' is defined.")
# answers cf_iris_lch (Lindzen et al., Sep 2002)
C("cf_iris_hm2", "cf_iris_lch", "Dennis Hartmann",
  "The negative correlation Lindzen relies on comes from how he defined his cloud-weighted temperature, not from the clouds.",
  "INFERENTIAL", "https://courses.seas.harvard.edu/climate/eli/Courses/global-change-debates/Sources/Iris-effect/more/hartmann-michelsen-BAMS-2002-reply.pdf",
  "negative correlation between CWT and average cloud fraction is a consequence of the definition of CWT",
  "Hartmann and Michelsen's reply to Lindzen's comment, Bulletin of the AMS, September 2002, same issue.")
# answers cf_iris (Lindzen et al., Mar 2001): the iris revived in a model
S("cf_iris_ms", "cf_iris", "Thorsten Mauritsen",
  "Adding an iris to a climate model brings both its warming and its rainfall changes closer to what has been observed.",
  "EVIDENTIAL", "https://www.nature.com/articles/ngeo2414",
  "We find that inclusion of such an effect in a climate model moves the simulated responses of both temperature and the hydrological cycle to rising atmospheric greenhouse gas concentrations closer to observations.",
  "Mauritsen and Bjorn Stevens (Max Planck Institute for Meteorology), Nature Geoscience, April 2015 (abstract). They call the iris 'a controversial hypothesis' and impose it by tuning the model's rain formation; they suggest storm clouds clumping together as a possible mechanism.")
# answers cf_iris_ms (Mauritsen & Stevens, Apr 2015)
C("cf_iris_dessler", "cf_iris_ms", "Andrew Dessler",
  "Even their imposed iris gives no strong negative feedback: less cloud lets heat out but sunlight in, and sensitivity only falls to 2.2°C.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2015/04/the-return-of-the-iris-effect/",
  "What they find is that, even though cloud cover is reduced as the climate warms, it does not generate a strong negative cloud feedback.",
  "Guest commentary on RealClimate, 24 April 2015: the model's sensitivity falls from 2.8°C to 2.2°C at most. He grants that the iris improves 'some aspects' of the simulations and calls it a 'what-if calculation'.")
# answers cf_iris_hm (Hartmann & Michelsen, Feb 2002) and the other early replies
C("cf_iris_review", "cf_iris_hm", "Richard Lindzen",
  "Twenty years on, high clouds clearly shrink with warming in both models and satellite data; the early denials don't stand.",
  "EVIDENTIAL", "https://doi.org/10.1007/s13143-021-00238-1",
  "At this point, the strong areal reduction of cirrus with warming appears very clearly in both climate models and satellite observations.",
  "Lindzen and Yong-Sang Choi, 'The Iris Effect: A Review', Asia-Pacific Journal of Atmospheric Sciences, April 2021 (abstract via Crossref). It answers the 'initial responses' that 'denied the existence and effectiveness of the iris effect'. It grants that 'different opinions remain as to the radiative effect' of these clouds, which decides whether the iris cools.")

# answers r_ecs (IPCC, Aug 2021): satellite radiation vs sea temperature
C("cf_lc09", "r_ecs", "Richard Lindzen",
  "Satellites show more heat leaving the tropics as the sea warms, implying stabilising feedbacks and low sensitivity; 11 models show the opposite.",
  "EVIDENTIAL", "https://doi.org/10.1029/2009GL039628",
  "The observed behavior of radiation fluxes implies negative feedback processes associated with relatively low climate sensitivity.",
  "Lindzen and Yong-Sang Choi, Geophysical Research Letters, August 2009 (abstract), from ERBE satellite data for 1985-1999. The paper put sensitivity at about 0.5°C. It predates AR6; its target is the models' higher values.")
# answers cf_lc09 (Lindzen & Choi, Aug 2009)
C("cf_lc09_tren", "cf_lc09", "Kevin Trenberth",
  "Their result depends on hand-picked start and end dates, ignores the Pinatubo eruption, and uses only the tropics; done properly, sensitivity is about 2.3°C.",
  "EVIDENTIAL", "https://courses.seas.harvard.edu/climate/eli/Courses/global-change-debates/Sources/Iris-effect/4-Trenberth-etal-2010.pdf",
  "As shown here, the approach taken by LC09 is flawed, and its results are seriously in error.",
  "Trenberth, John Fasullo, Chris O'Dell and Takmeng Wong, Geophysical Research Letters, February 2010 (doi 10.1029/2009GL042314). They add that Lindzen and Choi's own slope should have given 0.82°C, not 0.5°C, and that tropical regressions 'may have nothing to say about climate sensitivity'.")
# answers cf_lc09_tren (Trenberth et al., Feb 2010)
C("cf_lc11", "cf_lc09_tren", "Richard Lindzen",
  "Redone to meet the criticisms, with more data and the tropics treated as open to the rest of the globe, the result still stands: about 0.7°C.",
  "EVIDENTIAL", "https://courses.seas.harvard.edu/climate/eli/Courses/global-change-debates/Sources/Iris-effect/5-Lindzen-Choi-2011.pdf",
  "The earlier results are not significantly altered, and we show why these results differ from what others like Trenberth et al. (2010), and Dessler (2010) obtain.",
  "Lindzen and Choi, Asia-Pacific Journal of Atmospheric Sciences, August 2011 (doi 10.1007/s13143-011-0023-x). It concedes that the 2009 paper's no-feedback baseline was 'certainly incorrect'. It estimates 0.7°C (90% interval from 0.5°C) and concludes 'all current models seem to exaggerate climate sensitivity'.")

# answers r_ecs (IPCC, Aug 2021): clouds as cause, not just feedback
C("cf_sb11", "r_ecs", "Roy Spencer",
  "Satellite feedback estimates are skewed because natural cloud changes also drive temperature, hiding the true feedback; the data lean toward lower sensitivity.",
  "EVIDENTIAL", "https://doi.org/10.3390/rs3081603",
  "Here we present further evidence that this uncertainty from an observational perspective is largely due to the masking of the radiative feedback signal by internal radiative forcing, probably due to natural cloud variations.",
  "Spencer and William Braswell (University of Alabama in Huntsville), Remote Sensing, July 2011 (abstract via Crossref). It grants that 'it is not possible to accurately quantify this discrepancy' with traditional methods, and concludes that feedback diagnosis 'remains an unsolved problem'.")
# answers cf_sb11 (Spencer & Braswell, Jul 2011)
C("cf_wagner", "cf_sb11", "Wolfgang Wagner",
  "The journal's editor sides with the critics: the paper ignored the published arguments against it, should not have been published, and he resigns over it.",
  "NORMATIVE", "https://doi.org/10.3390/rs3092002",
  "In other words, the problem I see with the paper by Spencer and Braswell is not that it declared a minority view (which was later unfortunately much exaggerated by the public media) but that it essentially ignored the scientific arguments of its opponents.",
  "Wolfgang Wagner, editor-in-chief of Remote Sensing, resigning on 2 September 2011. "
  "He says comparable studies 'have already been refuted in open discussions and to some extend also in the literature', citing Trenberth et al. (2010), and that the reviewers missed it. "
  "He also protests that the authors and 'like-minded climate sceptics' much exaggerated the paper's conclusions in public. The paper was not retracted.")
# answers cf_wagner (Wagner, 2 Sep 2011)
C("cf_wagner_spencer", "cf_wagner", "Roy Spencer",
  "Answering the critics' arguments was the whole point of the paper, and the editor never asked us for our side.",
  "INFERENTIAL", "https://www.drroyspencer.com/2011/09/editor-in-chief-of-remote-sensing-resigns-from-fallout-over-our-paper/",
  "But the paper WAS precisely addressing the scientific arguments made by our opponents, and showing why they are wrong!",
  "His blog, 2 September 2011, the same day. He says he 'firmly' stands behind the paper and blames 'IPCC gatekeepers' for pressuring the journal.")
# answers cf_sb11 (Spencer & Braswell, Jul 2011)
C("cf_dessler11", "cf_sb11", "Andrew Dessler",
  "A decade of El Niño data shows clouds played only a tiny part in starting temperature swings; they amplify warming, they don't cause it.",
  "EVIDENTIAL", "https://www.sciencedaily.com/releases/2011/09/110906121951.htm",
  "The bottom line is that clouds have not replaced humans as the cause of the recent warming the Earth is experiencing",
  "Texas A&M release (via ScienceDaily), 6 September 2011, on Dessler, 'Cloud variations and the Earth's energy budget', Geophysical Research Letters (doi 10.1029/2011GL049236), which also answers Lindzen and Choi (2011). Its energy-budget estimate put non-cloud drivers of temperature at about 20 to 1 against cloud drivers.")
# answers cf_dessler11 (Dessler, 6 Sep 2011)
C("cf_dessler11_spencer", "cf_dessler11", "Roy Spencer",
  "Dessler's key ratio is off about tenfold: with the standard ocean and radiation data it's about 2 to 1, not 20 to 1.",
  "EVIDENTIAL", "https://www.drroyspencer.com/2011/09/the-good-the-bad-and-the-ugly-my-initial-comments-on-the-new-dessler-2011-study/",
  "I have what I believe to be good evidence that his calculation, though, is off by a factor of 10 or so.",
  "His blog, 7 September 2011, updated the next day after correspondence with Dessler, who agreed to reword his introduction. Spencer clarifies that 'we claim causation works in BOTH directions', not that clouds are the cause rather than a feedback.")

# supports r_ecs (IPCC, Aug 2021): where the mainstream now stands on clouds
S("cf_ar6", "r_ecs", "IPCC",
  "Clouds amplify warming: the net cloud feedback is positive, and a net negative one is very unlikely.",
  "AUTHORITY", "https://www.ipcc.ch/report/ar6/wg1/downloads/report/IPCC_AR6_WGI_Chapter07.pdf",
  "The net effect of changes in clouds in response to global warming is to amplify human-induced warming, that is, the net cloud feedback is positive (high confidence).",
  "AR6 Working Group I, Chapter 7 executive summary, August 2021. Net cloud feedback is 0.42 [-0.10 to +0.94] W/m2 per °C, and 'A net negative cloud feedback is very unlikely (high confidence).' The uncertainty range has narrowed by about 50% since AR5.")
S("cf_ceppi", "cf_ar6", "Paulo Ceppi",
  "Observed cloud behaviour, analysed statistically, shows cloud feedback will amplify warming, making sensitivity below 2°C very unlikely.",
  "EVIDENTIAL", "https://doi.org/10.1073/pnas.2026290118",
  "This constraint supports that cloud feedback will amplify global warming, making it very unlikely that climate sensitivity is smaller than 2 °C.",
  "Ceppi and Peer Nowack (Imperial College London), PNAS, July 2021 (significance statement via Crossref), a constraint from satellite observations rather than models alone.")
# answers cf_ar6 (IPCC, Aug 2021)
C("cf_doe_cloud", "cf_ar6", "DOE Climate Working Group",
  "High sensitivity comes mainly from positive cloud feedbacks, yet their size and even their sign remain very uncertain.",
  "INFERENTIAL", DOE_REPORT,
  "Higher values of ECS arise primarily from positive cloud feedbacks, whereas the magnitude and even the sign of the feedbacks are very uncertain.",
  "July 2025 report, Section 4.2. It doesn't cite AR6's cloud chapter. Section 4.1 grants that water-vapour and ice feedbacks alone may raise sensitivity to 'around 2°C'. Its Section 8 discusses the recent fall in Earth's reflectivity as a possible 'strong positive cloud feedback' or natural variability.")

# ---- 2e. The missing tropical "hot spot" (2007 - 2018) -------------------------
# answers r_attr (IPCC, August 2021)
C("hsp", "r_attr", "S. Fred Singer",
  "Greenhouse models predict faster warming high over the tropics; balloons and satellites don't show it, so humans can be only a minor cause.",
  "INFERENTIAL", NIPCC,
  "This mismatch of observed and calculated fingerprints clearly falsifies the hypothesis of anthropogenic global warming (AGW).",
  "Singer (ed.), 'Nature, Not Human Activity, Rules the Climate', the NIPCC summary, Heartland Institute, March 2008. The next sentence: 'anthropogenic GH gases can contribute only in a minor way to the current warming, which is mainly of natural origin.' It predates AR6 but targets the same attribution, which AR4 had already made. The 'fingerprint' is the tropical 'hot spot': warming that should grow with height in the tropical troposphere, peaking near 10 km.")
# reason for hsp
S("hsp_douglass", "hsp", "Douglass, Christy, Pearson & Singer",
  "In 22 models, tropical air 5 km up warms two to four times faster than measured; above 8 km models and data even disagree on direction.",
  "EVIDENTIAL", "https://doi.org/10.1002/joc.1651",
  "In layers near 5 km, the modelled trend is 100 to 300% higher than observed, and, above 8 km, modelled and observed trends have opposite signs.",
  "International Journal of Climatology, online December 2007 (abstract), the paper the NIPCC summary rests on. Its conclusion calls the region 'a clear signature of the trajectory of the climate system under enhanced greenhouse forcing'; it does not itself say warming is natural, but that model projections 'are likely too high'.")
# reason for hsp
S("hsp_unique", "hsp", "S. Fred Singer",
  "Only greenhouse warming produces that pattern; a brighter Sun or other natural causes wouldn't.",
  "INFERENTIAL", NIPCC,
  "Climate changes due to solar variability or other known natural factors will not yield this characteristic pattern; only sustained greenhouse warming will do so.",
  "The same NIPCC summary, March 2008, describing the models' fingerprint.")
# answers hsp_unique (Singer, Mar 2008)
C("hsp_any", "hsp_unique", "Gavin Schmidt",
  "Wrong premise: models put the same tropical warming peak aloft for doubled CO2 or a 2% brighter Sun; it follows any surface warming.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2007/12/tropical-troposphere-trends/",
  "If the pictures are very similar despite the different forcings that implies that the pattern really has nothing to do with greenhouse gas changes, but is a more fundamental response to warming (however caused).",
  "RealClimate, December 2007, answering Douglass, Christy, Pearson and Singer by name, three months before the NIPCC summary; Douglass et al. had made the same 'signature' point. The physics: moister air warms faster aloft. CO2 and the Sun differ in the stratosphere (see sun_strat). Steven Sherwood made the same point in June 2015: 'the warming maximum should happen equally whether warming is natural or human-induced' (UNSW Newsroom, from The Conversation).")
# answers hsp_any (Schmidt, Dec 2007)
C("hsp_any_mck", "hsp_any", "Ross McKitrick",
  "The layer is still the right test: the IPCC says only greenhouse forcing would explain strong warming there, so its absence hits the models' core.",
  "INFERENTIAL", MCK_JC18,
  "But the IPCC states that only greenhouse forcing would explain a strong historical warming trend in the target region.",
  "Climate Etc., 17 September 2018, on McKitrick and Christy, Earth and Space Science (doi 10.1029/2018EA000401): the 'uniqueness' criterion for testing models in the tropical 200-300 hPa layer. He calls the trait under test 'the set of parameterizations that yield amplified GHG-induced warming'. It doesn't name Schmidt. No reply to this point was found.")
# answers hsp_douglass (Douglass et al., Dec 2007)
C("hsp_santer08", "hsp_douglass", "Benjamin Santer",
  "With newer data and a proper test, models and observations of tropical warming aloft no longer seriously disagree.",
  "EVIDENTIAL", "https://doi.org/10.1002/joc.1756",
  "Our results contradict a recent claim that all simulated temperature trends in the tropical troposphere and in tropical lapse rates are inconsistent with observations.",
  "17 authors including Thorne, Wigley, Mears, Schmidt and Sherwood, International Journal of Climatology, October 2008 (abstract). It blames Douglass et al.'s result on older datasets and 'two methodological errors', the second 'application of an inappropriate statistical ‘consistency test’'.")
# answers hsp_santer08 (Santer et al., Oct 2008)
C("hsp_mmh", "hsp_santer08", "McKitrick, McIntyre & Herman",
  "Santer stopped in 1999; run the data through 2009 and the models' tropical warming differs significantly from the observations.",
  "EVIDENTIAL", "https://doi.org/10.1002/asl.290",
  "In data spanning 1979–2009, the observed trends are significant in some cases but tend to differ significantly from modeled trends.",
  "Ross McKitrick, Steve McIntyre and Chad Herman, Atmospheric Science Letters, 2010 (abstract). The same abstract grants that 'in data spanning 1979–1999, observed trends are not significantly different from zero or from model projections'. McKitrick says it recasts a rejected comment on Santer et al., whose comparison stopped at 1999 although data to 2007 existed (Climate Etc., September 2018). It tests trend sizes, not the ratio to the surface. No reply was found.")
# answers hsp_douglass (Douglass et al., Dec 2007)
C("hsp_sherwood15", "hsp_douglass", "Steven Sherwood",
  "Re-corrected weather-balloon records show tropical warming rising with height nearly as models predict: the 'hot spot' is there.",
  "EVIDENTIAL", "https://iopscience.iop.org/article/10.1088/1748-9326/10/5/054007/pdf",
  "This contradicts suggestions that atmospheric warming has slowed in recent decades or that it has not kept up with that at the surface.",
  "Sherwood and Nidhi Nishant (UNSW), Environmental Research Letters, May 2015: tropical warming of about 0.14 K/decade at the surface and 0.25 at 300 hPa, 1959-2012. It grants that 'tropospheric warming does not reach quite as high in the tropics and subtropics as predicted in typical models'. No published reply was found.")
# answers hsp_douglass (Douglass et al., Dec 2007)
C("hsp_santer17", "hsp_douglass", "Benjamin Santer",
  "The amplification of tropical warming with height now closely matches the models in an updated satellite record.",
  "EVIDENTIAL", "https://doi.org/10.1175/JCLI-D-16-0333.1",
  "It is shown that amplification of tropical warming between the lower and mid-to-upper troposphere is now in close agreement in the average of 37 climate models and in one updated satellite record.",
  "Santer, Solomon, Pallotta, Mears, Po-Chedley, Fu, Wentz et al., Journal of Climate, January 2017 (abstract). One record of several. The same paper answers Christy's 'three times' claim (see hot): corrected for stratospheric cooling, the ratio is about 1.7. A different paper from hot_santer.")
# answers hsp_santer17 (Santer et al., 2017)
C("hsp_mck_amp", "hsp_santer17", "Ross McKitrick",
  "Tested on trend sizes or on the ratio of upper-air to surface warming, across datasets and periods, models exaggerate the amplification.",
  "EVIDENTIAL", MCK_JC18,
  "So: whether we test the tropospheric trend magnitudes, or the ratio of tropospheric to surface trends, across all kinds of data sets, and across all major trend intervals, models have been shown to exaggerate the amplification rate and the warming rate, globally and in the tropics.",
  "Climate Etc., 17 September 2018, citing Klotzbach et al. (2009, 2010) and Vogelsang and Nawaz (2017) on the ratio, and McKitrick and Vogelsang (2014) on balloon trends from 1958. It doesn't name Santer 2017 or Sherwood 2015.")

# ---- 2f. How the human share is computed: optimal fingerprinting (2021 - 2022) --
# answers r_attr (IPCC, August 2021)
C("fp_mck", "r_attr", "Ross McKitrick",
  "The IPCC's main method for pinning warming on greenhouse gases, 'optimal fingerprinting', rests on a 1999 paper that left out a condition its statistics need, so its results are unreliable.",
  "INFERENTIAL", "https://judithcurry.com/2021/08/18/the-ipccs-attribution-methodology-is-fundamentally-flawed/",
  "One day after the IPCC released the AR6 I published a paper in Climate Dynamics showing that their “Optimal Fingerprinting” methodology on which they have long relied for attributing climate change to greenhouse gases is seriously flawed and its results are unreliable and largely meaningless.",
  "Climate Etc., 18 August 2021, on his comment in Climate Dynamics (doi 10.1007/s00382-021-05913-7) about Allen and Tett (1999), 'AT99'. "
  "The method 'works by regressing observed climate data onto simulated analogues from climate models', run with and without each cause of warming. "
  "His point: AT99 'left out the conditional independence assumption' of the Gauss-Markov theorem (that the errors must be independent of the explanatory variables), "
  "so 'there is no basis for treating past attribution results based on the AT99 method as robust or valid'. He doesn't re-run any attribution or give a different human share.")
# answers fp_mck (McKitrick, Aug 2021)
C("fp_allen", "fp_mck", "Myles Allen",
  "Even if the points mattered in 1999, they don't now: the human signal is so strong that a simple regression gives much the same answer.",
  "INFERENTIAL", "https://thegwpf.org/content/uploads/2021/10/Response-from-Allen.pdf",
  "The signal of human influence on climate is now so strong the fine details of the approach you use to estimate it barely matter.",
  "Allen (Oxford), first author of AT99, comments given to the press and published by the Global Warming Policy Foundation with McKitrick's paper, 18 October 2021. He says AT99 was superseded by Total Least Squares (Allen and Stott 2003) and newer methods, and that the main issue would make it 'overly conservative'. He grants McKitrick 'raises some helpful theoretical points'.")
# answers fp_allen (Allen, Oct 2021)
C("fp_mck_allen", "fp_allen", "Ross McKitrick",
  "Allen and Tett's 1999 method still underpins attribution; its 2003 successor is the same method with a different last step, and inherits the same problems.",
  "INFERENTIAL", "https://thegwpf.org/content/uploads/2021/10/Response-from-McK.pdf",
  "Allen and Stott (2003) is basically the same as AT99, just with a different last step (called Total Least Squares instead of Ordinary Least Squares).",
  "His reply in the same GWPF release, 18 October 2021. AT99 is Allen and Tett (1999); he writes that it 'has underpinned 20 years of climate attribution, and is still central, not only to IPCC reports and the climate literature, but to some claims at issue in climate litigation'. He adds that 'high school-level regression', as in Allen's simple check, isn't adequate for robust findings, and asks Allen and Tett 'either to refute or concede'. His May 2022 Climate Dynamics note (doi 10.1007/s00382-022-06315-z) argues Total Least Squares can be biased upward. No formal reply from Allen or Tett was found.")
# answers fp_mck (McKitrick, Aug 2021)
C("fp_chen", "fp_mck", "Chen, Chen & Mu",
  "Statisticians' review: under two conditions on the models' unforced runs, the method survives most of McKitrick's critique, and its consistency test works.",
  "INFERENTIAL", "https://arxiv.org/abs/2205.10508",
  "The residual consistency test suggested by Allen and Tett (1999) is valid for checking the agreement between the residual covariances of the null simulation and the physical observations.",
  "Hanyue Chen, Song Xi Chen (Peking University) and Mu Mu (Fudan University), arXiv preprint, May 2022. The conditions: the unforced 'null' run is independent of the observations and gives a consistent estimate of natural variability, both of which 'depend on the conduction and the quality of the climate models'. Published in Climate Dynamics, October 2023 (doi 10.1007/s00382-023-06975-5), saying the test is operational 'under certain conditions'.")
# answers fp_chen (Chen et al., May 2022)
C("fp_mck_chen", "fp_chen", "Ross McKitrick",
  "They just assume the missing condition holds, when whether it fails is the key problem.",
  "INFERENTIAL", "https://www.rossmckitrick.com/uploads/4/8/0/8/4808045/comments.chenetal.pdf",
  "The present authors go on simply to assume (line 229) that the condition holds, which makes much of their subsequent analysis irrelevant since the potential for the error independence condition to fail is one of the key problems for the AT99 method.",
  "His comments on the preprint, posted on his site (file dated June 2022). He opens: 'The authors have clearly grasped many of the core issues'. They predate the published version; no reply to that version was found.")
# answers r_attr (IPCC, August 2021)
C("fp_li", "r_attr", "Li, Chen, Yan & Zhang",
  "Fingerprinting's confidence ranges are too narrow: the uncertainty in human-caused warming should be wider than believed.",
  "EVIDENTIAL", "https://doi.org/10.1088/1748-9326/ac14ee",
  "The implication is that the ranges of uncertainties in important quantities such as attributable anthropogenic warming and climate sensitivity based on the optimal fingerprinting technique should be wider than what has been believed, especially when the signals are weak.",
  "Yan Li, Kun Chen, Jun Yan (University of Connecticut statisticians) and Xuebin Zhang (Environment and Climate Change Canada, a detection-and-attribution scientist), Environmental Research Letters, July 2021 (abstract), weeks before AR6. A critique from inside the field, with a fix: applied to mean temperature at global, continental and subcontinental scale, 'weaker detection and attribution conclusions are obtained with calibrated confidence intervals'. It doesn't dispute that the warming is human-caused. No reply was found.")

# ---- 6f. Wildfire (2016 - 2026) ---------------------------------------------------
# answers r_ext (IPCC, Aug 2021)
S("wf_ipcc", "r_ext", "IPCC",
  "Human influence has likely made fire weather (hot, dry, windy conditions) more frequent in some regions of every inhabited continent.",
  "AUTHORITY", IPCC_SPM,
  "This includes increases in the frequency of concurrent heatwaves and droughts on the global scale (high confidence), fire weather in some regions of all inhabited continents (medium confidence), and compound flooding in some locations (medium confidence).",
  "Statement A.3.5, August 2021, on compound extremes since the 1950s. The confidence for fire weather is medium. It is about fire weather, not area burned.")
S("wf_aw", "wf_ipcc", "Abatzoglou & Williams",
  "In western U.S. forests, human-caused warming dried out fuels and doubled the area burned since 1984.",
  "EVIDENTIAL", "https://doi.org/10.1073/pnas.1607171113",
  "We demonstrate that human-caused climate change caused over half of the documented increases in fuel aridity since the 1970s and doubled the cumulative forest fire area since 1984.",
  "John Abatzoglou and A. Park Williams, PNAS, October 2016 (Significance statement via Crossref). The same statement grants that 'numerous factors aided the recent rise in fire activity'.")
S("wf_wwa", "wf_ipcc", "World Weather Attribution",
  "Climate change made Quebec's peak fire weather of 2023 at least twice as likely and about 20% more intense.",
  "EVIDENTIAL", "https://www.worldweatherattribution.org/climate-change-more-than-doubled-the-likelihood-of-extreme-fire-weather-conditions-in-eastern-canada/",
  "Peak fire weather (FWI7x) like that experienced this year is at least twice as likely, and the intensity has increased by about 20% due to human-induced climate change.",
  "WWA rapid study, 22 August 2023, on eastern Canada's record season. It deliberately studies fire-weather indices 'rather than on fire regime variables such as area burned', and notes that fuels, ignitions and fire management also matter.")
S("wf_brown23", "wf_ipcc", "Patrick Brown",
  "Warming has already raised the expected frequency of extreme daily wildfire growth in California by about a quarter.",
  "EVIDENTIAL", "https://www.nature.com/articles/s41586-023-06444-3",
  "So far, anthropogenic warming has enhanced the aggregate expected frequency of extreme daily wildfire growth by 25%",
  "Brown, Hanley, Mahesh, Reed, Strenfel, Davis, Kochanski and Clements, Nature, online 30 August 2023 (abstract): fires of 2003-2020 re-run under pre-industrial temperature and aridity. The abstract grants that quantifying warming's share 'is difficult because of numerous confounding factors'.")
# answers wf_brown23 (his own paper, Aug 2023)
C("wf_brown_fp", "wf_brown23", "Patrick Brown",
  "I left out forest management and other factors as important as climate, because they'd spoil the clean climate narrative Nature's editors wanted.",
  "NORMATIVE", "https://www.foxnews.com/us/california-scientist-left-out-full-truth-climate-change-wildfire-study-published",
  "knew that it would detract from the clean narrative centered on the negative impact of climate change and thus decrease the odds that the paper would pass muster with Nature’s editors and reviewers.",
  "From his essay 'I Left Out the Full Truth to Get My Climate Change Paper Published', The Free Press, 5 September 2023 (paywalled), as quoted by Fox News, September 2023. He stands by the paper's findings.")
# answers wf_brown_fp (Brown, Sep 2023)
C("wf_skipper", "wf_brown_fp", "Magdalena Skipper",
  "Nature's editor: the journal has no preferred narrative; editors decide only on whether research meets its criteria for publication.",
  "NORMATIVE", "https://www.foxnews.com/us/california-scientist-left-out-full-truth-climate-change-wildfire-study-published",
  "When it comes to science, Nature does not have a preferred narrative.",
  "Nature's editor-in-chief, in a statement quoted by Fox News, September 2023. The same statement says Brown's account reflects 'poor research practices'. No published reply from Brown to it was found.")
# answers r_ext (IPCC, Aug 2021): the fire part of 'worsening extremes'
C("wf_lomborg20", "r_ext", "Bjorn Lomborg",
  "Worldwide, fire burns less land than it used to: a third less since 1900, thanks to farming, fire suppression and forest management.",
  "EVIDENTIAL", "https://nzherald.co.nz/world/bjorn-lomborg-responses-to-australian-bush-fires-are-just-plain-wrong/MESKRWDEH5ZZHHPJC6JLMW44TQ",
  "Since 1900, global burnt area has reduced by more than one-third, because of agriculture, fire suppression and forest management.",
  "Op-ed, New Zealand Herald, 18 February 2020, on Australia's 2019-20 fires. He argues that blaming warming 'rests on cherry-picking' the regions that burned more. He grants that studies project a climate-driven rise in Australia's burned area, which he expects to become detectable in the 2040s.")
# answers wf_lomborg20 (Lomborg, Feb 2020)
C("wf_jones", "wf_lomborg20", "Matthew W. Jones",
  "The global fall in burned area is mostly African savannas; meanwhile warming is making fire weather worse almost everywhere.",
  "EVIDENTIAL", "https://doi.org/10.1029/2020RG000726",
  "Overall, BA has reduced by 27% globally in the past two decades, due in large part to a decline in BA in African savannahs.",
  "Jones, Abatzoglou, Veraverbeke, Andela, Lasslop, Forkel, Smith, Burton, Betts, van der Werf, Sitch, Canadell, Le Quéré et al., Reviews of Geophysics, June 2022 (abstract; open author copy at orca.cardiff.ac.uk/150936). BA is burned area. The same abstract finds burned area up about 50% or more in some forests, the Pacific U.S. and high latitudes among them, and that climate change exerts 'a pervasive upwards pressure on fire globally'. Niels Andela, whose 2017 Science paper first reported the decline, is a co-author.")
# answers wf_jones (Jones et al., Jun 2022)
C("wf_lomborg26", "wf_jones", "Bjorn Lomborg",
  "Climate is global, so judge it by global data; pointing at a few regions' fires while the planet burns less is cherry-picking.",
  "INFERENTIAL", "https://capitalethiopia.com/2026/08/30/the-world-is-burning-less-why-dont-we-ever-hear-about-it/",
  "Climate change is a global issue, so it should be assessed using global data.",
  "Syndicated column, 30 August 2026 (Capital, Ethiopia). It reports 2026 global burned area 41% below the 2012-25 average. It grants that in France and Spain 'a record June heatwave dried out vegetation'. It doesn't name Jones et al.; it answers the regional and forest-versus-global point.")
# answers wf_ipcc (IPCC, Aug 2021)
C("wf_doe", "wf_ipcc", "DOE Climate Working Group",
  "The IPCC has made no attribution assessment of wildfires, and satellite data show global wildfire activity falling this century.",
  "EVIDENTIAL", DOE_REPORT,
  "As shown in Figure 6.8.1, global wildfire activity as measured by European Space Agency shows a downward trend in the 21st century.",
  "Section 6.8, July 2025. It opens 'The IPCC has not provided an attribution assessment of wildfires' and stresses fire suppression and forest management. It grants 'evidence that the intensity of fires in some regions is worsening'.")
# answers wf_doe (DOE, Jul 2025)
C("wf_marlon", "wf_doe", "Jennifer Marlon",
  "The global decline is farmers' land use in African grasslands, unrelated to greenhouse gases; forest burned area, U.S. included, has risen.",
  "EVIDENTIAL", "https://drive.google.com/uc?export=download&id=1knIpC4vGrZXDsrF13RC2CujCjhbILgaa",
  "The global decline in burned area is driven by land use change in African grasslands, which is not related to greenhouse gas emission impacts, whilst burned area in forested regions – including the US – has increased in recent decades.",
  "Wildfire section of the Dessler-Kopp 'Climate Experts' Review of the DOE Climate Working Group Report', September 2025 (doi 10.22541/essoar.175745244.41950365/v2), by Juliann Aukema, Theodore Keeping, Jennifer Marlon (Yale), Louis Verchot and Emily Williams. The DOE section rests its 'fire deficit' on Marlon's own 2012 paper, which the review says it misreads. On the IPCC line, the review points to AR6 sections 11.8.3 and 12.4.6.2: 'These are both attribution statements.' No DOE reply on wildfire was found.")

# ---- 4c. Water vapour (2007 - 2011), under r_ecs ------------------------------------
C("wv_ball", "r_ecs", "Tim Ball",
  "Water vapour is 95% of the greenhouse gases and by far the most important; human CO2 is a minor player.",
  "EVIDENTIAL", "https://ofcomswindlecomplaint.net/FullComplaint/p40.htm",
  "and of that very small percentage of greenhouse gas, 95% of it is water vapour, it’s the most important greenhouse gas.",
  "Channel 4's 'The Great Global Warming Swindle', March 2007, from the transcript published by the film's critics (page 40), after narration that 'CO2 is a relatively minor greenhouse gas'. Later in the film (page 76) Ball likens human CO2 to 'one nut on the right rear wheel' while ignoring 'the transmission, which is the water vapour'. It predates AR6; its target is CO2's warming power.")
C("wv_lacis", "wv_ball", "Andrew Lacis",
  "CO2 is the control knob: gases that don't condense hold the temperature up, and water vapour and clouds follow as feedbacks.",
  "INFERENTIAL", "https://doi.org/10.1126/science.1190653",
  "Noncondensing greenhouse gases, which account for 25% of the total terrestrial greenhouse effect, thus serve to provide the stable temperature structure that sustains the current levels of atmospheric water vapor and clouds via feedback processes that account for the remaining 75% of the greenhouse effect.",
  "Lacis, Schmidt, Rind and Ruedy (NASA GISS), 'Atmospheric CO2: Principal Control Knob Governing Earth's Temperature', Science, October 2010 (abstract via Europe PMC). It concedes water vapour's share is the larger; its point is which gas sets the level. It names a 1991 Lindzen paper as an example of the water-vapour claim, not Ball.")
C("wv_spencer", "wv_lacis", "Roy Spencer",
  "The paper simply assumes water vapour and clouds can only be feedbacks, so its model experiment proves what it assumed.",
  "INFERENTIAL", "https://www.drroyspencer.com/2010/10/does-co2-drive-the-earths-climate-system-comments-on-the-latest-nasa-giss-paper/",
  "As I have already pointed out, the authors have predetermined what they would find.",
  "His blog, 16 October 2010. He doesn't back Ball's conclusion: he writes that CO2 'really does have a strong effect on the Earth's climate system'. His objection is that natural water-vapour or cloud changes could also drive climate.")
C("wv_lacis11", "wv_spencer", "Andrew Lacis",
  "Modern climate models assume nothing about water vapour and clouds: they come out of the model's physics, and perturbed water vapour returns within weeks.",
  "INFERENTIAL", "https://judithcurry.com/2011/10/09/atmospheric-co2-the-greenhouse-thermostat/",
  "In current climate GCMs no such assumptions are being made.",
  "Guest post on Judith Curry's Climate Etc., 9 October 2011, naming Spencer. He says Spencer's point 'might have been a valid point if we had used an old 1970s vintage 1-D model'. He grants that the paper is not an explanation for past decadal temperature change. No further reply from Spencer was found.")

# ---- 2g. Volcanoes (2009 - 2012), under r_attr --------------------------------------
C("vol_plimer", "r_attr", "Ian Plimer",
  "Volcanoes add far more CO2 to the oceans and air than humans do.",
  "EVIDENTIAL", "https://www.earthmagazine.org/article/comment-volcanic-versus-anthropogenic-carbon-dioxide-missing-science",
  "Volcanoes add far more carbon dioxide to the oceans and atmosphere than humans.",
  "His 2009 best-seller 'Heaven and Earth: Global Warming, the Missing Science', as quoted by its critic Terry Gerlach in EARTH Magazine (no open copy of the book was found). Plimer is a geologist (University of Adelaide).")
C("vol_monbiot", "vol_plimer", "George Monbiot",
  "The U.S. Geological Survey finds humans produce 130 times more CO2 than volcanoes.",
  "AUTHORITY", "https://web.archive.org/web/20110302201745/http://www.abc.net.au/lateline/content/2009/s2772906.htm",
  "The US geological survey shows that human beings produce 130 times more carbon dioxide than volcanoes.",
  "Debate with Plimer on ABC Lateline, 15 December 2009 (transcript, Wayback copy). The presenter added that USGS volcanologist Terrance Gerlach had confirmed that the figure counts undersea volcanoes.")
C("vol_plimer_sub", "vol_monbiot", "Ian Plimer",
  "The USGS figure covers land volcanoes; over 85% of volcanoes are undersea and unmeasured, their CO2 deduced from rock chemistry.",
  "INFERENTIAL", "https://web.archive.org/web/20110302201745/http://www.abc.net.au/lateline/content/2009/s2772906.htm",
  "more than 85 per cent of the world's volcanoes we do not measure, we do not see, these are submarine volcanoes that release carbon dioxide and we deduce from the chemistry of the rocks how much carbon dioxide is released.",
  "The same broadcast, 15 December 2009. Asked whether he stood by his book's claim, he said there are '220,000 undersea volcanoes that we know about'.")
C("vol_gerlach", "vol_plimer_sub", "Terry Gerlach",
  "Undersea emissions are measured and included: all volcanoes together give off a small fraction of human CO2, and Plimer's hot-spring figure has no source.",
  "EVIDENTIAL", "https://www.earthmagazine.org/article/comment-volcanic-versus-anthropogenic-carbon-dioxide-missing-science",
  "If this is neither seen nor measured, then how does Plimer know how much carbon dioxide a hot spring emits?",
  "USGS volcanologist, EARTH Magazine, 20 January 2012, naming Plimer. Published estimates for 'subaerial and submarine volcanoes' are 150-270 million tonnes a year, against 36,300 million from human activity in 2008: over 130 times more, even at the top estimate. His peer-reviewed version is 'Volcanic versus anthropogenic carbon dioxide', Eos, June 2011 (doi 10.1029/2011EO240001).")

# ---- 4d. The second law of thermodynamics (2009 - 2010), under r_ecs ---------------
C("sl_gt", "r_ecs", "Gerlich & Tscheuschner",
  "The atmospheric greenhouse effect is fictitious: a colder atmosphere warming the surface would break the second law of thermodynamics.",
  "INFERENTIAL", "https://arxiv.org/abs/0707.1161",
  "According to the second law of thermodynamics such a planetary machine can never exist.",
  "Gerhard Gerlich and Ralf Tscheuschner, physicists, International Journal of Modern Physics B, January 2009 (doi 10.1142/S021797920904984X; arXiv abstract, first posted 2007). The abstract concludes 'the atmospheric greenhouse conjecture is falsified.'")
C("sl_halpern", "sl_gt", "Joshua Halpern",
  "They apply the second law to only half the exchange: the surface sends more heat up than the air sends down, so the whole process is allowed.",
  "INFERENTIAL", "https://doi.org/10.1142/S021797921005555X",
  "They claim that radiative heat transfer from a colder atmosphere to a warmer surface is forbidden, ignoring the larger transfer in the other direction which makes the complete process allowed.",
  "Halpern, Colose, Ho-Stuart, Shore, Smith and Zimmermann, comment in the same journal, April 2010 (abstract via Crossref). It also says ignoring heat capacity leads them to have the surface cooling 'by 100 K or more at night'.")
C("sl_gt_r", "sl_halpern", "Gerlich & Tscheuschner",
  "Halpern and colleagues misstate our arguments, so their comment is scientifically empty; they don't even define the greenhouse effect they defend.",
  "INFERENTIAL", "https://doi.org/10.1142/S0217979210055573",
  "Since Halpern et al. communicate our arguments incorrectly, their comment is scientifically vacuous.",
  "Their reply, same issue, April 2010 (abstract via Crossref). It denies applying the Clausius statement to one side only, and calls CO2's influence on climate 'non-measurable, i.e., physically non-existing'.")
C("sl_spencer", "sl_gt", "Roy Spencer",
  "A leading skeptic: heat still flows from warm to cold, but a cooler object that slows heat loss makes a warm one hotter, like a blanket.",
  "INFERENTIAL", "https://www.drroyspencer.com/2010/07/yes-virginia-cooler-objects-can-make-warmer-objects-even-warmer-still/",
  "Even though the direction of flow of heat never changes (it is always from warmer to cooler objects), a cooler object can still make a warm object even hotter.",
  "'Yes, Virginia, Cooler Objects Can Make Warmer Objects Even Warmer Still', his blog, 23 July 2010, written in reply to emails invoking the second law. It doesn't name Gerlich and Tscheuschner; it answers the argument.")

# ---- 11. Is much of the warming a natural ocean cycle? (2012 - 2025) ------------
C("nat", "root", "Ka-Kit Tung",
  "A recurring Atlantic-centred ocean cycle caused 40% of the past 50 years' warming; the human-caused trend was overestimated about twofold.",
  "SUBDEBATE", "https://doi.org/10.1073/pnas.1212471110",
  "Quantitatively, the recurrent multidecadal internal variability, often underestimated in attribution studies, accounts for 40% of the observed recent 50-y warming trend.",
  "Tung and Jiansong Zhou (University of Washington, applied mathematics), PNAS, January 2013 (abstract via Crossref), from HadCRUT4 and the 353-year Central England record. They find a steady human-caused warming of 0.07-0.08°C a decade since 1910, with the AMO's ups and downs on top, including the early-20th-century warming. The abstract says the human trend 'might have been overestimated by a factor of two in the second half of the 20th century'. Tung accepts human-caused warming.")
# answers nat (Tung & Zhou, Jan 2013): the method of isolating the AMO
C("nat_mann14", "nat", "Michael Mann",
  "The usual way of isolating the Atlantic cycle, removing a straight-line trend, inflates it and credits it with warming that was actually forced.",
  "INFERENTIAL", "http://www.meteo.psu.edu/holocene/public_html/Mann/articles/articles/MannEtAlGRL14.pdf",
  "Such procedures yield an AMO signal with an inflated amplitude and biased phase, attributing some of the recent NH mean temperature rise to the AMO.",
  "Mann, Steinman and Miller (Penn State), Geophysical Research Letters, May 2014 (doi 10.1002/2014GL059233; author's copy). It targets the 'detrended-AMO' approach and names Wyatt & Curry's 'stadium wave'. It does not name Tung and Zhou. It continues: 'The true AMO signal, instead, appears likely to have been in a cooling phase in recent decades, offsetting some of the anthropogenic warming.'")
S("nat_booth", "nat_mann14", "Ben Booth",
  "In a climate model, pollution aerosols and volcanoes explain 76% of the North Atlantic's multidecadal temperature swings usually credited to a natural cycle.",
  "EVIDENTIAL", "https://doi.org/10.1038/nature10946",
  "Here we use a state-of-the-art Earth system climate model to show that aerosol emissions and periods of volcanic activity explain 76 per cent of the simulated multidecadal variance in detrended 1860-2005 North Atlantic sea surface temperatures.",
  "Booth, Dunstone, Halloran, Andrews and Bellouin (Met Office Hadley Centre), Nature, April 2012 (abstract via Europe PMC), using the HadGEM2-ES model. It predates Tung and Zhou; Mann et al. 2014 cite it in support. It grants that for 1910-1940 its estimates 'do not explain the entire observed trend'.")
# answers nat_booth (Booth, Apr 2012)
C("nat_zhang13", "nat_booth", "Rong Zhang",
  "That model gets North Atlantic ocean heat, salinity and the warming pattern wrong, which casts considerable doubt on aerosols driving the swings.",
  "EVIDENTIAL", "https://doi.org/10.1175/JAS-D-12-0331.1",
  "These discrepancies cast considerable doubt on the claim that aerosol forcing drives the bulk of this multidecadal variability.",
  "Zhang, Delworth, Sutton, Hodson, Dixon, Held, Kushnir, Marshall, Ming, Msadek, Robson, Rosati, Ting and Vecchi (NOAA GFDL and others), Journal of the Atmospheric Sciences, April 2013 (abstract via Crossref), naming Booth et al.")
# answers nat_mann14 (Mann et al., May 2014)
C("nat_lewis14", "nat_mann14", "Nic Lewis",
  "Mann's new measure of the Atlantic cycle just tracks how far observations outpace the models, and turns negative when the models run too hot.",
  "INFERENTIAL", "https://judithcurry.com/2014/05/19/critique-of-manns-new-paper-characterizing-the-amo/",
  "Mann’s differenced-AMO merely reflects, on a smoothed basis, the extent to which the observed NH temperature outpaces climate model simulated NH temperature, going negative when models simulate an unrealistically high temperature rise.",
  "Guest post on Climate Etc., 19 May 2014, using Mann's published code. Lewis, an independent researcher: 'Had I been a reviewer, I would have pointed this out and recommended rejection.' Kravtsov, Wyatt, Curry and Tsonis answered Mann's stadium-wave point separately in GRL, October 2014 (doi 10.1002/2014GL061416). No reply from Mann to Lewis was found.")

# a reason for nat: the early-20th-century warming
S("nat_early", "nat", "Judith Curry",
  "The 1910-1945 warming was over 40% of all warming since 1900 but came with only 10% of the CO2 rise, so greenhouse gases did little.",
  "EVIDENTIAL", "https://www.commerce.senate.gov/services/files/f739759e-3f1b-447e-a1eb-d42bbe70454e",
  "The period 1910-1945 comprises over 40% of the warming since 1900, but is associated with only 10% of the carbon dioxide increase since 1900.",
  "Testimony to the Senate Commerce subcommittee hearing 'Data or Dogma?', 8 December 2015. The next sentence: 'Clearly, human emissions of greenhouse gases played little role in causing this early warming.' The same testimony cites Tung and Zhou's 40%.")
# answers nat_early (Curry, Dec 2015)
C("nat_hegerl", "nat_early", "Gabriele Hegerl",
  "CO2's effect grows with the logarithm of its concentration, so the early rise counted for more; about half of the 1901-1950 warming was forced.",
  "INFERENTIAL", "https://pmc.ncbi.nlm.nih.gov/articles/PMC6033150/",
  "Since CO2 forcing is logarithmic with concentration, early forcing is disproportionally important.",
  "Hegerl, Brönnimann, Schurer and Cowan, 'The early 20th century warming: Anomalies, causes, and consequences', WIREs Climate Change, 2018 (doi 10.1002/wcc.522, open access). It estimates 'about a half (40–54%; p > .8)' of 1901-1950 warming was forced, by greenhouse gases and a lull in volcanic eruptions, partly offset by aerosols. It grants 'Natural variability also made a large contribution', notably to the 1920s-30s Arctic warming. It doesn't name Curry.")
# answers nat_hegerl (Hegerl et al., 2018): the logarithm point
C("nat_curry19", "nat_hegerl", "Judith Curry",
  "Each CO2 molecule did matter more back then, but not that much: the early warming came with 10 ppm more CO2, a comparable recent warming with 97.",
  "INFERENTIAL", "https://judithcurry.com/2019/01/23/early-20th-century-global-warming/",
  "Back when CO2 concentrations were lower, each molecule had a greater radiative impact – but not THAT much.",
  "'Early 20th century global warming', Climate Etc., 23 January 2019, on Hegerl et al., which she calls 'actually pretty good (as far as it goes)'. She adds: 'Until we can explain the early 20th century warming, I have little confidence IPCC and NCA4 attribution statements regarding the cause of the recent warming.' The DOE report (July 2025, Section 8.3.1) repeats the point. No reply from Hegerl's group was found.")
# answers nat_hegerl (Hegerl et al., 2018): the attribution method
C("nat_curry19_fp", "nat_hegerl", "Judith Curry",
  "Hegerl's fingerprinting ignores the fingerprints of multidecadal ocean variability, calling on it only when forcing can't explain the observations.",
  "INFERENTIAL", "https://judithcurry.com/2019/01/23/early-20th-century-global-warming/",
  "The “fingerprinting” approach used by Hegerl et al. ignores the fingerprints of multi-decadal variability; multi-decadal variability is only invoked when the forcing is insufficient to explain the observations.",
  "Same post, January 2019. She also writes that how Hegerl et al. reach 40-54% 'isn’t clear' and that her own back-of-envelope calculations suggest a smaller number.")

# a reason for nat (Curry, Apr 2017)
S("nat_curry17", "nat", "Judith Curry",
  "Attribution studies ignore the large multidecadal ocean oscillations, which have been estimated to cause 20% to 100% of the recent warming.",
  "INFERENTIAL", "https://judithcurry.com/2017/04/15/discussion-thread-reactions-to-house-hearing/",
  "The attribution studies fail to account for the large multi-decadal (and longer) oscillations in the ocean, which have been estimated to account for 20% to 40% to 50% to 100% of the recent warming.",
  "Her own comment (15 April 2017, 1:25 pm) on Climate Etc., after her House Science Committee testimony of 29 March 2017. She names no sources for the range there; her 2015 Senate testimony cites Tung and Zhou's 40%.")
# answers nat_curry17 (Curry, Apr 2017)
C("nat_schmidt17", "nat_curry17", "Gavin Schmidt",
  "No credible study shows ocean cycles explain the long-term trend: they only move heat around, yet the oceans as a whole are gaining heat.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2017/04/judy-currys-attribution-non-argument/",
  "To see why, note that ocean dynamics changes only move energy around – to warm somewhere, they have to cool somewhere else.",
  "'Judy Curry's attribution non-argument', RealClimate, 18 April 2017, quoting her comment in full. Rising ocean heat content since 1955 means more energy is coming in than going out, which internal sloshing can't do. He also says attribution studies 'DO account for low-frequency internal variability'. No reply from Curry was found.")

# answers nat (Tung & Zhou and others)
C("nat_stolpe", "nat", "Martin Stolpe",
  "Matching real Atlantic and Pacific swings against unforced model runs, these ocean cycles caused under 10% of late-20th-century warming.",
  "EVIDENTIAL", "https://doi.org/10.1175/JCLI-D-16-0803.1",
  "Less than 10% of the observed global warming during the second half of the twentieth century is caused by internal variability in these two ocean basins, reinforcing the attribution of most of the observed warming to anthropogenic forcings.",
  "Stolpe, Medhaug and Knutti (ETH Zurich), Journal of Climate, August 2017 (abstract via Crossref). It answers 'recent studies' crediting internal variability with 'significant parts' of the early and late 20th-century warming. It grants internal variability 'contributed to the warming between the 1920s and 1940s', up to 0.15°C peak to peak.")

# answers nat: is there an internal ocean oscillation at all?
C("nat_mann20", "nat", "Michael Mann",
  "Models and observations show no real decades-long internal ocean oscillation; the apparent 40-50-year cycle in global temperature is a response to forcing.",
  "EVIDENTIAL", "https://doi.org/10.1038/s41467-019-13823-w",
  "A distinct (40–50 year timescale) spectral peak that appears in global surface temperature observations appears to reflect the response of the climate system to both anthropogenic and natural forcing rather than any intrinsic internal oscillation.",
  "Mann, Steinman and Miller, Nature Communications, January 2020 (abstract). It says this bears on 'the validity of previous studies attributing certain long-term climate trends to internal low-frequency climate cycles'. Only El Niño-scale variability stood out from the noise.")
# answers nat_mann20 (Mann et al., Jan 2020)
C("nat_muller", "nat_mann20", "Gisela Müller-Plath",
  "Model control runs may not reflect the real climate; ancient proxy records, including Mann's own earlier work, do show the Atlantic oscillation.",
  "INFERENTIAL", "https://www.frontiersin.org/journals/earth-science/articles/10.3389/feart.2020.559337/full",
  "Since it is unclear to which extent the modeled “internal variability” reflects real conditions, the control simulations cannot be trusted unless their results were validated with paleoclimate data.",
  "'Absence of Evidence Is No Evidence of Absence', Frontiers in Earth Science, November 2020, a commentary naming Mann et al. 2020. She is a psychologist (TU Berlin, Department of Psychology and Ergonomics), not a climate scientist. She notes that Mann and Park (1994) found 'robust and significant AMO frequencies' in proxy data.")
# answers nat_muller (Müller-Plath, Nov 2020); she is its ref. 58
C("nat_mann21", "nat_muller", "Michael Mann",
  "The multidecadal swings in pre-industrial proxy records came from bursts of volcanic eruptions, not from an internal ocean cycle.",
  "EVIDENTIAL", "http://www.meteo.psu.edu/holocene/public_html/Mann/articles/articles/MannEtAlScience21.pdf",
  "We find no evidence for an internally generated 50- to 70-year multidecadal oscillatory signal despite continued claims that proxy data reveal such a signal",
  "Mann, Steinman, Brouillette and Miller, Science, March 2021 (doi 10.1126/science.abc5810; author's copy). The citation in that sentence is Müller-Plath (2020). It grants that proxy data 'do demonstrate multidecadal oscillatory behavior during the preindustrial era', and concludes there is 'no compelling evidence for internal multidecadal oscillations in the climate system'.")
# answers nat_mann21 (Mann et al., Mar 2021)
C("nat_kravtsov25", "nat_mann21", "Sergey Kravtsov",
  "Observed decades-long swings are stronger than the models' and differently patterned, likely reflecting internal ocean dynamics the models miss.",
  "EVIDENTIAL", "https://journals.plos.org/climate/article?id=10.1371/journal.pclm.0000519",
  "In the ensemble average, the simulated SLP pattern is negatively correlated with the observed pattern, which hints at root cause of the observed vs. simulated multidecadal-signal differences, with the former likely reflecting internal ocean dynamics and the latter largely consistent with the ultra-low-frequency atmospheric noise.",
  "Andrew Westgate and Kravtsov (University of Wisconsin-Milwaukee), PLOS Climate, October 2025, comparing CMIP5/6 models with two 20th-century reanalyses. Kravtsov co-wrote the stadium-wave papers with Curry. It cites Mann et al. 2020 but not the 2021 paper, and it doesn't estimate what share of the warming these swings caused.")

# answers nat (IPCC, Aug 2021)
C("nat_ipcc", "nat", "IPCC",
  "Since 1850-1900, natural drivers changed global temperature by only -0.1 to +0.1°C, and internal variability such as ocean cycles by -0.2 to +0.2°C.",
  "AUTHORITY", IPCC_SPM,
  "natural drivers changed global surface temperature by –0.1°C to +0.1°C, and internal variability changed it by –0.2°C to +0.2°C.",
  "Statement A.1.3, August 2021: the end of the sentence after the one quoted in r_attr (its first half, on greenhouse gases and aerosols, is aer_ipcc). It names no paper.")
# answers nat_ipcc (IPCC, Aug 2021)
C("nat_doe", "nat_ipcc", "DOE Climate Working Group",
  "Averaging many model runs cancels the ocean cycles, because each run has them at different times, so attribution erases natural variability.",
  "INFERENTIAL", DOE_REPORT,
  "Once the simulations of the ensemble members and different models are averaged, the natural internal variability contribution is averaged out owing to differences in phasing, effectively cancelling the role of natural internal variability in the attribution process.",
  "Section 8.3.1, July 2025 (Christy, Curry, Koonin, McKitrick, Spencer). It quotes AR6's -0.2 to +0.2°C and says 'this minimal contribution of natural variability has been disputed'. It adds that once the 1976-77 Pacific shift is accounted for, '40 percent or more of the warming in the second half of the 20th century' is natural, citing Tung and Zhou among others.")

# ---- 12. Aerosols: air pollution's cooling (2004 - 2025) ---------------------------
# supports r_attr (IPCC, Aug 2021): the split behind "about all of the warming"
S("aer_ipcc", "r_attr", "IPCC",
  "Greenhouse gases alone warmed the planet 1.0 to 2.0°C; other human pollution, mainly aerosols, cancelled 0 to 0.8°C of that.",
  "AUTHORITY", IPCC_SPM,
  "It is likely that well-mixed GHGs contributed a warming of 1.0°C to 2.0°C, other human drivers (principally aerosols) contributed a cooling of 0.0°C to 0.8°C",
  "Statement A.1.3, August 2021, the same paragraph as r_attr. 'About all of the warming' is greenhouse gases warming more than all of it, with aerosols (fine particles of air pollution that reflect sunlight and brighten clouds) masking part. How big that masking is remains the least certain number in the sum. Figure SPM.2 is headed 'greenhouse gas warming partly masked by aerosol cooling'.")

# ---- 12a. Is aerosol cooling small, so sensitivity low? (2015 - 2020), under r_ecs --
C("aer_lewis15", "r_ecs", "Nic Lewis",
  "If aerosols cool as little as Stevens's new estimate says, observed warming implies doubling CO2 warms only about 1.45°C.",
  "INFERENTIAL", "https://judithcurry.com/2015/03/19/implications-of-lower-aerosol-forcing-for-climate-sensitivity/",
  "Compared with using the AR5 aerosol forcing estimates, the preferred ECS best estimate using an 1859–1882 base period reduces by 0.2°C to 1.45°C, with the TCR best estimate falling by 0.1°C to 1.21°C.",
  "Guest post on Climate Etc. (also on Climate Audit), 19 March 2015, rerunning his energy-budget estimate with Stevens's aerosol forcing. He adds that the 95% upper bound falls from 4.05°C to 2.2°C, 'below the ECS of all CMIP5 climate models except GISS-E2-R and inmcm4'. The logic: less aerosol cooling means more of the net push went into the warming seen, so the climate is less sensitive.")
S("aer_stevens15", "aer_lewis15", "Bjorn Stevens",
  "Aerosol cooling can't be stronger than about -1 W/m2, or the warming before 1950 couldn't have happened: it is smaller and surer than thought.",
  "EVIDENTIAL", "https://doi.org/10.1175/JCLI-D-14-00656.1",
  "These findings suggest that aerosol radiative forcing is less negative and more certain than is commonly believed.",
  "'Rethinking the Lower Bound on Aerosol Radiative Forcing', Journal of Climate, online March 2015, issue June 2015 (abstract). Stevens directs the Max Planck Institute for Meteorology. The paper makes no claim about climate sensitivity, and he disowned Lewis's inference (aer_stevens_st).")
# answers aer_lewis15 (Lewis, Mar 2015)
C("aer_stevens_st", "aer_lewis15", "Bjorn Stevens",
  "The author himself: my aerosol paper does not support claims that the climate is insensitive to CO2.",
  "INFERENTIAL", "https://web.archive.org/web/20210907113236/https://mpimet.mpg.de/fileadmin/grafik/presse/News/AerosolForcing-Statement-BjornStevens.pdf",
  "I do not believe that my work supports these suggestions, or inferences.",
  "Statement posted by his institute, 2 April 2015 (archived copy; the original link is dead). 'These suggestions' are that surface temperatures are 'rather insensitive' to CO2. He says he 'did not speculate' about sensitivity, that he and others believe more than 2°C per doubling 'is consistent with both my new study and our best understanding', and his institute's page concedes 'the most extreme sensitivities' look less likely if he is right.")
# answers aer_stevens15 (Stevens, 2015)
C("aer_kretz", "aer_stevens15", "Kretzschmar et al.",
  "In full climate models, early warming tells you little about aerosol strength: some warm early despite strong aerosol cooling.",
  "EVIDENTIAL", "https://doi.org/10.1175/JCLI-D-16-0668.1",
  "In particular, some models simulate a warming in the early industrial period despite a strong (very negative)",
  "Jan Kretzschmar, Salzmann, Mülmenstädt, Boucher and Quaas (Leipzig University), comment in Journal of Climate, August 2017 (abstract; the sentence ends with a symbol for aerosol forcing). They say Stevens's simple scaling with sulfur emissions overstates early-20th-century aerosol forcing, when pollution was concentrated in fewer regions.")
# answers aer_kretz (same issue, Aug 2017)
C("aer_stevens17", "aer_kretz", "Bjorn Stevens",
  "The model that most contradicts my bound does so through an implausible aerosol response to early Asian pollution.",
  "EVIDENTIAL", "https://doi.org/10.1175/JCLI-D-17-0034.1",
  "The model that best exemplifies this difference, and that is most clearly in conflict with the hypothesis of Stevens, does so because of an implausible aerosol response to the initial rise in anthropogenic aerosol precursor emissions in East and South Asia",
  "Stevens and Stephanie Fiedler, reply in the same issue, August 2017 (abstract): the comment 'provides little basis for revising this lower bound.'")
# answers aer_stevens15 (Stevens, 2015)
C("aer_booth", "aer_stevens15", "Ben Booth",
  "With different but plausible assumptions, Stevens's method gives a much weaker limit, one that rules out none of the strongly cooling models.",
  "INFERENTIAL", "https://centaur.reading.ac.uk/80629/1/Booth_etal_comment.pdf",
  "In summary, we conclude that global mean energy balance arguments put forward by S15 imply an overly strong constraint that is inconsistent with what we see in current process-based climate models.",
  "Booth, Harris, Jones, Wilcox, Hawcroft and Carslaw (Met Office Hadley Centre and others), comment in Journal of Climate, November 2018 (open copy, University of Reading). They call his Northern Hemisphere-only test 'a more questionable constraint' because it ignores heat carried across the equator.")
# answers aer_booth (same issue, Nov 2018)
C("aer_stevens18", "aer_booth", "Bjorn Stevens",
  "Even granting the critics' points, my lower bound stays 0.5 W/m2 weaker than the IPCC's 2013 one.",
  "INFERENTIAL", "https://doi.org/10.1175/JCLI-D-18-0185.1",
  "Two of these have been raised and addressed elsewhere; here I additionally show that even if they have merit the S15 lower bound remains substantially (0.5 W m–2) less negative than that given in the AR5.",
  "Reply in Journal of Climate, November 2018 (abstract). He adds one way he could be wrong, cloud effects of smoke from biomass burning, which would 'again raise the specter of greater warming from ongoing reductions in SO2 emissions.'")
# answers aer_stevens15 (Stevens, 2015) -- Stevens is the last of its 33 authors
C("aer_bellouin", "aer_stevens15", "Nicolas Bellouin",
  "A 33-author review, Stevens among them, puts aerosol cooling at -2.0 to -0.4 W/m2, shifted toward stronger cooling than the IPCC's 2013 range.",
  "AUTHORITY", "https://doi.org/10.1029/2019RG000660",
  "Those intervals are of similar width to the last Intergovernmental Panel on Climate Change assessment but shifted toward more negative values.",
  "Bellouin, Quaas, Gryspeerdt ... Stevens, 'Bounding Global Aerosol Radiative Forcing of Climate Change', Reviews of Geophysics, March 2020 (abstract): 68% range -1.6 to -0.6 W/m2. Stevens's later view, as a co-author: his -1.0 bound sits inside the range and is no longer its edge. It fed the AR6 assessment.")

# ---- 12b. The 1940s-1970s cooling (2007 - 2009), under r_attr ---------------------
C("aer_ball", "r_attr", "Tim Ball",
  "CO2 can't be the driver: after 1940 our emissions soared while global temperature fell; the facts didn't fit the theory.",
  "EVIDENTIAL", "https://ofcomswindlecomplaint.net/FullComplaint/p39.htm",
  "Temperature went up significantly up to 1940 when human production of CO2 was relatively low; and then in the post-war years, when industry and the economies of the world really got going, and human production of CO2 just soared, the global temperature was going down; in other words, the facts didn’t fit the theory.",
  "Ball (a retired geography professor) in Channel 4's 'The Great Global Warming Swindle', March 2007, from the transcript the film's critics published (the same site as the lag claim). The narrator says temperatures fell 'for four decades'. Critics said the film's graph exaggerated the dip.")
# answers aer_ball (the film, Mar 2007)
C("aer_rc07", "aer_ball", "William Connolley & Gavin Schmidt",
  "That mid-century cooling is well explained: climate models reproduce it, largely as the effect of sulphate air pollution.",
  "INFERENTIAL", "https://www.realclimate.org/index.php/archives/2007/03/swindled/",
  "the 40-70 cooling type period is readily explained, in that the GCMs are quite happy to reproduce it, as largely caused by sulphate aerosols.",
  "RealClimate, 'Swindled!', March 2007, the post quoted in lag_rc. They call the film's omission 'lying to us by omission'. Sulphate haze came from burning coal and oil; clean-air laws cut it from the 1970s.")
# answers aer_ball (the film, Mar 2007)
C("aer_thompson", "aer_ball", "David Thompson",
  "Part of the drop is a measuring artefact: a sudden 0.3°C fall in 1945 comes from a change in how ships measured sea temperature.",
  "EVIDENTIAL", "https://doi.org/10.1038/nature06982",
  "We argue that the abrupt temperature drop of approximately 0.3 degrees C in 1945 is the apparent result of uncorrected instrumental biases in the sea surface temperature record.",
  "Thompson, Kennedy, Wallace and Jones, Nature, May 2008 (abstract via Europe PMC). It calls the 1940-1970 cooling 'slight' and says the fix changes mid-century variability 'but not estimates of the century-long trend'. Lindzen (aer_lindzen) allowed it 'may, in fact, be a legitimate correction'.")
# answers aer_rc07 (RealClimate, Mar 2007)
C("aer_lindzen", "aer_rc07", "Richard Lindzen",
  "Models match that cooling only because each one picks its own, essentially unknown amount of aerosol cooling: arbitrary tuning.",
  "INFERENTIAL", "https://arxiv.org/pdf/0809.3762",
  "The IPCC regularly, through the 4th assessment, boasted of the ability of models to simulate this cooling (while failing to emphasize that each model required a different specification of completely undetermined aerosol cooling in order to achieve this simulation (Kiehl, 2007)).",
  "'Climate Science: Is it currently designed to answer questions?', arXiv, September 2008. Lindzen (MIT) is the best-known scientist doubting high sensitivity. He goes on: 'Improvements in our understanding of aerosols are increasingly making such arbitrary tuning somewhat embarrassing'.")
S("aer_kiehl", "aer_lindzen", "Jeffrey Kiehl",
  "A modeller's own check: models' total human push differs twofold, and the more sensitive models use less of it, mostly through aerosols.",
  "EVIDENTIAL", "https://doi.org/10.1029/2007GL031383",
  "It is found that the total anthropogenic forcing for a wide range of climate models differs by a factor of two and that the total forcing is inversely correlated to climate sensitivity.",
  "Kiehl (NCAR), Geophysical Research Letters, November 2007 (abstract): 'Much of the uncertainty in total anthropogenic forcing derives from a threefold range of uncertainty in the aerosol forcing used in the simulations.' Kiehl doesn't use the word tuning; that is Lindzen's reading.")
# answers aer_lindzen (Lindzen, Sep 2008)
C("aer_wild", "aer_lindzen", "Martin Wild",
  "The aerosol dimming is measured, not invented: sunlight at the ground fell from the 1950s to the 1980s, even under clear skies, then recovered.",
  "EVIDENTIAL", "https://doi.org/10.1029/2008JD011470",
  "Variations are not only found under cloudy but also under cloud-free atmospheres, indicative of an anthropogenic contribution through changes in aerosol emissions governed by economic developments and air pollution regulations.",
  "Wild (ETH Zurich), 'Global dimming and brightening: A review', JGR Atmospheres, May 2009 (abstract). It doesn't name Lindzen. A concession: 'Current climate models, in general, tend to simulate these decadal variations to a much lesser degree.'")

# ---- 1c. The 1970s 'global cooling' scare (2004 - 2018), under cons ----------------
# answers cons: scientists' agreement has been wrong before
C("aer_will", "cons", "George Will",
  "Today's confidence deserves doubt: thirty years ago the fashionable panic was global cooling.",
  "INFERENTIAL", "https://web.archive.org/web/20231120190202/https://www.washingtonpost.com/wp-dyn/articles/A20998-2004Dec22.html",
  "Which is why 30 years ago the fashionable panic was about global cooling.",
  "'Global Warming? Hot Air', Washington Post column, 22 December 2004 (archived), praising Michael Crichton's novel State of Fear. The sentence before: 'we do not know how much warming is occurring'. He cites 1970s press and Science articles. It predates Cook's 2013 count but answers the same appeal to scientific agreement. The cooling worries of that time were partly about aerosols.")
# answers aer_will (Will, Dec 2004), named in its sidebar
C("aer_peterson", "aer_will", "Thomas Peterson",
  "There was no 1970s cooling consensus: the papers of 1965-79 projecting warming far outnumbered those projecting cooling.",
  "EVIDENTIAL", "https://nora.nerc.ac.uk/id/eprint/11584/1/2008bams2370%252E1.pdf",
  "A review of the climate science literature from 1965 to 1979 shows this myth to be false.",
  "Peterson (NOAA), William Connolley and John Fleck, 'The Myth of the 1970s Global Cooling Scientific Consensus', Bulletin of the American Meteorological Society, September 2008 (open copy, NERC repository): 7 cooling, 20 neutral and 44 warming papers. Its sidebar of people 'perpetuating the myth' quotes Will (2004) and Crichton.")
# answers aer_peterson (BAMS, Sep 2008)
C("aer_richard", "aer_peterson", "Kenneth Richard",
  "Counting papers that stressed the cooling or doubted CO2's role, there were 285 'cooling' papers from 1960 to 1989, not 7.",
  "EVIDENTIAL", "https://notrickszone.com/2016/09/13/massive-cover-up-exposed-285-papers-from-1960s-80s-reveal-robust-global-cooling-scientific-consensus/",
  "If including papers published between 1960 and 1989, the “non-consensus” or “cooling” papers reaches 285.",
  "NoTricksZone, 13 September 2016, naming Peterson et al. He puts the figure at '220 papers for the 1965-’79 period'. His count includes papers that only described the observed cooling, not ones that forecast it.")
# answers aer_richard (NoTricksZone, Sep 2016)
C("aer_kirtley", "aer_richard", "David Kirtley",
  "The list is sloppy: it reuses a quarter of Peterson's own papers, labels them all 'cooling', and confuses describing a cooling with predicting one.",
  "EVIDENTIAL", "https://skepticalscience.com/70s-cooling-myth-tricks-part-I.html",
  "NTZ has double counted 25% of PCF08's list of papers; and he has categorized them all as \"cooling\".",
  "Skeptical Science, 3 May 2018, Part I of two. He notes the list is numbered to 307 while claiming 285, with three papers listed twice. No reply from Richard was found.")

# ---- 7c. Cleaner ship fuel and faster warming (2023 - 2025), under ecs_hansen -------
S("aer_hansen23", "ecs_hansen", "James Hansen",
  "Aerosols hide much of greenhouse warming; as pollution falls, warming should speed up from 0.18 to at least 0.27°C a decade after 2010.",
  "INFERENTIAL", "https://doi.org/10.1093/oxfclm/kgad008",
  "However, decline of aerosol emissions since 2010 should increase the 1970–2010 global warming rate of 0.18°C per decade to a post-2010 rate of at least 0.27°C per decade.",
  "'Global warming in the pipeline', Oxford Open Climate Change, November 2023 (abstract), the paper behind ecs_hansen. It says equilibrium warming for today's greenhouse gases 'is 10°C, which is reduced to 8°C by today's human-made aerosols'. Bigger aerosol cooling, and a climate that warmed anyway, together imply high sensitivity.")
# answers aer_hansen23 (Hansen, Nov 2023)
C("aer_gettelman", "aer_hansen23", "Andrew Gettelman",
  "Models put the 2020 ship-fuel rule's warming push at about 0.12 W/m2: real, but small.",
  "EVIDENTIAL", "https://doi.org/10.1029/2024GL109077",
  "Model simulations indicate that since 2020 shipping regulations have induced a net radiative forcing of +0.12 Wm−2.",
  "Gettelman, Christensen, Diamond, Gryspeerdt, Manshausen, Stier, Watson-Parris, Yoshioka and others, Geophysical Research Letters, August 2024 (abstract). The 2020 rule cut sulfur in ship fuel by about 80%. A partial concession: the abstract also says 'Shipping emissions changes could be accelerating global warming.'")
# answers aer_gettelman (models, Aug 2024)
C("aer_hansen25", "aer_gettelman", "James Hansen",
  "Satellites show Earth darkening by 1.7 W/m2, about 0.5 of it from cleaner ships: far more than the models' estimate.",
  "EVIDENTIAL", "https://www.columbia.edu/~jeh1/mailings/2025/Acceleration.06February2025.pdf",
  "We evaluated the 1.7 W/m2 darkening of Earth as about 0.5 W/m2 ship aerosols, 0.15 W/m2 sea ice albedo, but mostly cloud feedback.",
  "Hansen and Pushker Kharecha, mailing of 6 February 2025, on Hansen et al., 'Global Warming Has Accelerated', Environment: Science and Policy for Sustainable Development, 3 February 2025 (doi 10.1080/00139157.2025.2434494). The paper says modelled ship forcings of 0.07-0.15 W/m2 'would not have much effect', and that 'aerosol cooling, and thus climate sensitivity, are understated' by the IPCC.")
# answers aer_hansen25 (Hansen, Feb 2025)
C("aer_mann25", "aer_hansen25", "Michael Mann",
  "Much of Hansen's case is wrong: warming continues at a steady rate, not an acceleration.",
  "INFERENTIAL", "https://salon.com/2025/02/06/a-recent-report-finds-climate-change-is-accelerating-faster-than-predicted-some-experts-disagree",
  "the truth is bad enough — the planet continues to warm at a steady rate and will do so until our carbon emissions reach zero.",
  "Mann to Salon, 6 February 2025, saying 'unfortunately a lot of what Jim says is simply wrong'. He and Ken Caldeira point to Zeke Hausfather's finding that recent warming is consistent with existing models, and Mann warns against using acceleration claims to argue for geoengineering. The Hansen-Mann quarrel also appears at ecs_mann.")
# answers aer_mann25 (Mann/Hausfather, Feb 2025)
C("aer_hansen25r", "aer_mann25", "James Hansen",
  "The IPCC's models do speed up, but they can't match the observed acceleration, and they don't use the IPCC's own aerosol history.",
  "EVIDENTIAL", "https://www.columbia.edu/~jeh1/mailings/2025/Acceleration.12Feb2025.pdf",
  "Thus, the average of IPCC models yields global warming acceleration, but it cannot match observed acceleration and the results certainly do not support IPCC's best estimate for aerosol forcing.",
  "Hansen and Kharecha, 'Global Warming Has Accelerated. Why? What Are the Consequences?', 12 February 2025, answering 'Reaction 2' (that IPCC models give the acceleration without a ship effect) and the 'model fog' argument. It doesn't name Mann or Hausfather.")

# ---- 9b. Climategate: did the scientists hide the decline? (2009 - 2011) ----------
# answers hs_nrc (NRC, Jun 2006: late 20th century plausibly warmest in a millennium)
C("cg_mcintyre", "hs_nrc", "Steve McIntyre",
  "The 'warmest in a millennium' story was kept tidy by hiding data: the IPCC's graph cut off a tree-ring record's post-1960 decline.",
  "EVIDENTIAL", "https://climateaudit.org/2009/12/10/ipcc-and-the-trick/",
  "raising serious questions about the role of IPCC itself in “hiding the decline” in the Briffa reconstruction.",
  "Climate Audit, 10 December 2009, three weeks after the CRU emails leaked. If tree rings stopped tracking temperature after 1960, they may have missed past warmth too. He sets out the September 1999 emails among the IPCC authors: Folland's 'dilutes the message', Mann's 'potential distraction/detraction' and Briffa's 'pressure to present a nice tidy story'. He says Jones's 'Mike's Nature trick' email of November 1999 concerned a different figure, for the WMO, made by a different method. Briffa's own email in the post says 'the recent warmth was probably matched about 1000 years ago.'")
# answers cg_mcintyre (McIntyre, Dec 2009)
C("cg_commons", "cg_mcintyre", "House of Commons Science and Technology Committee",
  "'Trick' and 'hide the decline' were casual words in private emails, not part of a systematic attempt to mislead.",
  "AUTHORITY", "https://publications.parliament.uk/pa/cm200910/cmselect/cmsctech/387/38703.htm",
  "We are content that the phrases such as \"trick\" or \"hiding the decline\" were colloquial terms used in private e-mails and the balance of evidence is that they were not part of a systematic attempt to mislead.",
  "'The disclosure of climate data from the Climatic Research Unit', HC 387, 31 March 2010, after a one-day hearing. It concludes that 'within our limited inquiry' the scientific reputation of Phil Jones and CRU 'remains intact'. The same summary faults climate scientists for not publishing all their raw data and computer code. It looked at Jones's WMO email, not the IPCC drafting that McIntyre describes.")
# answers cg_mcintyre (McIntyre, Dec 2009)
C("cg_psu", "cg_mcintyre", "Penn State University",
  "A panel of Penn State scholars cleared Michael Mann of research misconduct.",
  "AUTHORITY", "https://www.psu.edu/news/university-park/story/investigation-climate-scientist-penn-state-complete",
  "A panel of leading scholars has cleared a well-known Penn State climate scientist of research misconduct, following a four-month internal investigation by the University.",
  "University news release, 1 July 2010. The investigation asked whether Mann had 'seriously deviated from accepted practices'. An inquiry in February 2010 had already dismissed the other three of the four allegations. The full report linked from the release no longer loads.")
# answers cg_psu (Penn State, Jul 2010)
C("cg_crook", "cg_psu", "Clive Crook",
  "The Penn State inquiry was a whitewash: it threw out three charges unexamined and treated Mann's prestige as proof of innocence.",
  "NORMATIVE", "https://www.theatlantic.com/politics/archive/2010/07/climategate-and-the-big-green-lie/59709/",
  "The Penn State inquiry exonerating Michael Mann -- the paleoclimatologist who came up with \"the hockey stick\" -- would be difficult to parody.",
  "The Atlantic, 14 July 2010. Crook is no skeptic: he writes that climate science 'points to a risk that the world needs to take seriously' and that he is 'for a carbon tax'. He quotes Richard Lindzen, a witness to the panel: 'It's thoroughly amazing.' The same piece also attacks the UK inquiries.")
# answers cg_mcintyre (McIntyre, Dec 2009)
C("cg_mr", "cg_mcintyre", "Muir Russell review",
  "Tree rings' post-1960 divergence wasn't hidden: it is openly discussed in the literature, and the scientists' honesty isn't in doubt.",
  "AUTHORITY", "https://assets.uea.ac.uk/f/185167/x/a14880ea53/the-independent-climate-change-email-review.pdf",
  "We find that divergence is well acknowledged in the literature, including CRU papers.",
  "Independent Climate Change E-mails Review, chaired by Sir Muir Russell and commissioned by UEA, 7 July 2010, chapter 7. Its headline finding is that the CRU scientists' 'rigour and honesty as scientists are not in doubt'. It makes a concession: the 1999 WMO cover figure was misleading, because 'It did not make clear that in one case the data post 1960 was excluded, and it was not explicit on the fact that proxy and instrumental data were spliced together.' It found the AR4 figure not misleading, and mentions the TAR figure only in passing.")
# answers cg_mr (Muir Russell, Jul 2010)
C("cg_montford", "cg_mr", "Andrew Montford",
  "The inquiries took CRU's explanations on trust and gave critics no fair chance to answer.",
  "NORMATIVE", "https://wattsupwiththat.com/2010/09/14/damning-new-investigation-into-climategate-inquiries/",
  "While CRU justifications and explanations were willingly accepted without any serious probing, critics were denied adequate opportunity to respond and to counter demonstrably inaccurate claims.",
  "Global Warming Policy Foundation press release for his report 'The Climategate Inquiries', 14 September 2010, as reposted on WUWT. It covers the Commons, Oxburgh and Muir Russell inquiries and calls for 'a thorough, independent and impartial investigation'. Montford wrote 'The Hockey Stick Illusion' and runs the skeptic blog Bishop Hill.")
# answers cg_montford (Montford, Sep 2010)
C("cg_commons11", "cg_montford", "House of Commons Science and Technology Committee",
  "The reviews had flaws, but their recommendations are sound; UEA should make the changes and move on.",
  "AUTHORITY", "https://publications.parliament.uk/pa/cm201011/cmselect/cmsctech/444/44409.htm",
  "While we do have some reservations about the way in which UEA operated, the SAP review and the ICCER set out clear and sensible recommendations.",
  "'The Reviews into the University of East Anglia's Climatic Research Unit's E-mails', HC 444, 25 January 2011, the new Parliament's committee looking again at the reviews. It grants part of the critics' case: the Oxburgh panel's five-page report gives 'an impression that it was not as thorough as the ICCER and was produced quickly in an attempt to be helpful to UEA', and the Muir Russell review 'did not fully investigate the serious allegation relating to the deletion of e-mails'. Its conclusions don't name Montford.")
# answers cg_mr (Muir Russell, Jul 2010)
C("cg_curry", "cg_mr", "Judith Curry",
  "Saying the divergence was discussed in the literature doesn't excuse it: deleting adverse data from the IPCC and WMO figures was misleading and dishonest.",
  "NORMATIVE", "https://judithcurry.com/2011/02/22/hiding-the-decline/",
  "It is obvious that there has been deletion of adverse data in figures shown IPCC AR3 and AR4, and the 1999 WMO document.",
  "'Hiding the Decline', Climate Etc., 22 February 2011, after the inquiries, prompted by Richard Muller calling it 'dishonest'. She answers the defence that there was no attempt to hide the divergence, the inquiries' finding, without naming them. She calls media claims of hidden global cooling inaccurate, and says tree-ring work is outside her own expertise. 'AR3' is the TAR.")
# answers cg_curry (Curry, Feb 2011)
C("cg_schmidt", "cg_curry", "Gavin Schmidt",
  "Disagreeing about how a summary graph should be drawn is no ground for calling anyone dishonest.",
  "NORMATIVE", "https://judithcurry.com/2011/02/22/hiding-the-decline/",
  "Accusations of dishonesty are way beyond a difference of opinion on how a graph should be displayed.",
  "A comment on Curry's post, the same day. He concedes the WMO figure was not documented well enough ('which in the WMO report they were not sufficiently so, but were fine in the IPCC graphs'). He says the 'dilutes the message' email was about a different issue, the Briffa series' lack of century-scale variation.")

# ---- 7d. Past climates: high CO2 and ice ages (2003 - 2014) ---------------------------
# answers r_ecs (IPCC, Aug 2021; the 2003 target was the IPCC's 2001 range)
C("pc_sv", "r_ecs", "Shaviv & Veizer",
  "Over 545 million years, cosmic rays explain most temperature swings; doubling CO2 warms tropical seas at most about 1.9°C, likely 0.5°C.",
  "EVIDENTIAL", "https://rock.geosociety.org/net/gsatoday/archive/13/7/pdf/i1052-5173-13-7-4.pdf",
  "we find that with none of the CO2 reconstructions can the doubling effect of CO2 on low-latitude sea temperatures be larger than ~1.9 °C, with the expected value being closer to 0.5 °C.",
  "Nir Shaviv (astrophysicist, Hebrew University) and Jan Veizer (geochemist), 'Celestial driver of Phanerozoic climate?', GSA Today, July 2003. They tie changes in cosmic rays to the solar system's passage through the galaxy's spiral arms. They grant that the CO2 reconstructions are 'internally inconsistent', and that global changes should exceed tropical ones.")
# answers pc_sv (Shaviv & Veizer, Jul 2003)
C("pc_royer04", "pc_sv", "Dana Royer",
  "The geological record shows CO2 was low whenever ice sheets lasted and high in warmer times; cosmic rays matter only secondarily.",
  "EVIDENTIAL", "https://rock.geosociety.org/net/gsatoday/archive/14/3/pdf/i1052-5173-14-3-4.pdf",
  "CO2 was low (<500 ppm) during periods of long-lived and widespread continental glaciations and high (>1000 ppm) during other, warmer periods.",
  "Royer, Berner, Montañez, Tabor and Beerling, 'CO2 as a primary driver of Phanerozoic climate', GSA Today, March 2004, naming Shaviv and Veizer. They correct the shell-isotope temperature record for ocean acidity (pH), and the corrected record fits the glacial record better.")
# answers pc_royer04 (Royer et al., Mar 2004)
C("pc_sv04", "pc_royer04", "Shaviv & Veizer",
  "Royer's acidity correction is arbitrary; even granting it, sensitivity comes out only somewhat higher than ours, barely touching the IPCC's lower limit.",
  "INFERENTIAL", "https://rock.geosociety.org/gsatoday/comment-reply/pdf/i1052-5173-14-3-e4.pdf",
  "the pH correction implies only a somewhat higher global temperature sensitivity than that in Shaviv and Veizer (2003)",
  "Comment in GSA Today's online forum, June 2004, with a short version in the July 2004 print issue, which says 'such a correction is entirely arbitrary, because we do not have any constraints for the pH of Phanerozoic seawater'. They grant the correction 'is likely to have played some role'.")
# answers pc_sv04 (Shaviv & Veizer, Jun 2004)
C("pc_royer04r", "pc_sv04", "Dana Royer",
  "They misstate our method; CO2 and the glacial record agree, so CO2 is a primary driver and cosmic rays second-order.",
  "INFERENTIAL", "https://rock.geosociety.org/net/gsatoday/archive/14/7/pdf/gt0407.pdf",
  "Cosmic ray flux is likely only of second-order significance",
  "Reply by Royer, Berner, Montañez, Tabor and Beerling, GSA Today, July 2004, p. 18, beside the comment. It calls the claim that they correlated CO2 with the pH-corrected record 'simply untrue', and says the ice-volume correction applies only to major glaciations.")
# answers pc_sv (Shaviv & Veizer, Jul 2003)
C("pc_royer07", "pc_sv", "Dana Royer",
  "Modelling CO2 over 420 million years against the proxy record shows a weak CO2 effect is highly unlikely; sensitivity was probably above 1.5°C.",
  "EVIDENTIAL", "https://www.nature.com/articles/nature05699",
  "Our estimates are broadly consistent with estimates based on short-term climate records, and indicate that a weak radiative forcing by carbon dioxide is highly unlikely on multi-million-year timescales.",
  "Royer, Berner and Park, Nature, March 2007 (abstract). The abstract doesn't name Shaviv. No reply from Shaviv was found. His 2023 review with Svensmark and Veizer (Annals of the New York Academy of Sciences, doi 10.1111/nyas.14920) names CO2 and cosmic-ray ionization together as the two main drivers.")
# answers r_attr (IPCC, Aug 2021; Moore was answering AR5's 2013 version)
C("pc_moore", "r_attr", "Patrick Moore",
  "An ice age 450 million years ago, when CO2 was ten times today's, undercuts the certainty that CO2 emissions drive global warming.",
  "EVIDENTIAL", "https://wattsupwiththat.com/2014/02/26/confessions-of-a-greenpeace-droput-to-the-u-s-senate-on-climate-change/",
  "Then an Ice Age occurred 450 million years ago when CO2 was 10 times higher than today.",
  "A Greenpeace co-founder who left it, in written testimony to the Senate Environment and Public Works oversight subcommittee, 25 February 2014, as posted on WUWT the next day. He targets AR5's 'extremely likely' attribution statement, the forerunner of A.1.3.")
# answers pc_moore (Moore, Feb 2014)
C("pc_royer06", "pc_moore", "Dana Royer",
  "The Late Ordovician ice age doesn't break the CO2 link: with a dimmer Sun, ice sheets could form at much higher CO2.",
  "INFERENTIAL", "https://www.droyer.wescreates.wesleyan.edu/PhanCO2(GCA).pdf",
  "although this threshold was likely higher during the Paleozoic due to a lower solar luminosity at that time.",
  "'CO2-forced climate thresholds during the Phanerozoic', Geochimica et Cosmochimica Acta, 2006 (author's copy). It predates Moore but answers his argument. With a Sun about 4% fainter, a 500 ppm threshold today corresponds to about 3000 ppm then, and models give 2240-3920 ppm. It grants that the Ordovician 'presents a critical test' and that 'it is unclear what CO2 levels were during this event'. No reply from Moore was found.")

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
valid_bases = {"", "EVIDENTIAL", "AUTHORITY", "DEFINITIONAL", "NORMATIVE", "INFERENTIAL", "SUBDEBATE"}
for n in N:
    assert n[5] in valid_bases, (n[0], n[5])
    # A subdebate hangs from the topic, and only the topic has subdebates.
    assert (n[5] == "SUBDEBATE") == (n[2] == "root"), ("subdebate link", n[0])
    assert n[2] is None or n[2] in keys[:keys.index(n[0])], ("anchor must come first", n[0], n[2])
excerpts = [n[7] for n in N]
assert len(excerpts) == len(set(excerpts)), "two claims quote the same words"

next_id = 1
lines.append('name: "ClimateCaseSourced"\n')
lines.append("# Whether humans are causing global warming, entered by one reader in the voices")
lines.append("# of the people who said each thing. Every claim carries the page it came from")
lines.append("# and the words on it; the sources were opened on 2026-10-30 and 2026-11-21.")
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
      "Every page below was opened and quoted on 2026-10-30 (three research passes) or 2026-11-21 (five more). PDFs were read as "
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
