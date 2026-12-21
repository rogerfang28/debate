# Emits test/scenarios/Co2OriginCase.pbtxt: the claim that the rise in CO2 since
# industrialisation is mostly natural, as Hermann Harde put it in a peer-reviewed
# paper in 2017, with the whole published argument both ways. Built 2026-11-28.
#
# Source rule: peer-reviewed papers and major scientific assessments, plus the
# journal's own statements about the paper. Exceptions, each labelled where used:
# the editors' commentary and Harde's answer to it are quoted from Retraction
# Watch's page (the journal's page asks for a CAPTCHA); Harde's 2017 figures are
# as RealClimate listed them word for word (the paper is paywalled); and the
# skeptics who reject the claim speak from their own site, a column, a blog, a
# guest post and a government report.
#
# Kept out by the source rule: Spencer's 2014 blog post leaning toward a natural
# share (mentioned in his description), Salby's lectures, Segalstad's essays,
# Berry's 2020 preprint reply to Andrews and Andrews's 2022 preprint reply to
# Harde & Salby (both mentioned, neither peer-reviewed), and Beck's 2008 paper,
# which was not opened.
#
# Every excerpt is one sentence, exact, and was checked against its page on
# 2026-11-28. Plain words in every summary and description.
#
# Dec 2026: a Conclusion box for every subdebate, with the later replies each one
# needed (Engelbeen's pages, Andrews 2020, Dengler & Reid 2023, Wang 2013, Bastos
# 2016, the board members' commentary, Köhler to Retraction Watch); all checked
# against their pages on 2026-12-07. Harde & Salby 2021 moved under Andrews 2020,
# the paper it answers by name.
import io
import os
import os as _os, sys as _sys
_sys.path.insert(0, _os.path.dirname(_os.path.abspath(__file__)))
from source_kinds import kind as source_kind  # debate.Source.kind, stated per address

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "Co2OriginCase.pbtxt")

RC_HARDE = "https://www.realclimate.org/index.php/archives/2017/02/something-harde-to-believe/"
KOEHLER = "https://www.soest.hawaii.edu/oceanography/faculty/zeebe_files/Publications/KoehlerGPC17.pdf"
CAWLEY = "http://theoval.cmp.uea.ac.uk/publications/pdf/ef2011a.pdf"
BERRY = "https://sciencepublishinggroup.com/article/10.11648/j.ijaos.20190301.13"
HARDE19 = "https://sciencepublishinggroup.com/article/10.11648/j.earth.20190803.13"
HS21 = "https://scienceofclimatechange.org/wp-content/uploads/Harde-and-Salby-2021-What-Controls-CO2.pdf"
HUMLUM = "https://agris.fao.org/search/en/records/65df2c914c5aef494fe077bf"
BECK = "https://ideas.repec.org/a/sae/engenv/v18y2007i2p259-282.html"
EE_COMMENTS = "https://pure.rug.nl/ws/files/14453908/2007EnergyEnvironMeijer.pdf"
AR6_CH5 = "https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-5/"
RW = "https://retractionwatch.com/2018/04/23/flawed-climate-science-paper-exposed-potential-weaknesses-in-peer-review-process/"
LAW_DOME = "https://www.ncei.noaa.gov/pub/data/paleo/icecore/antarctica/law/law2006-co2-noaa.txt"
DOE_REPORT = "https://www.energy.gov/sites/default/files/2025-07/DOE_Critical_Review_of_Impacts_of_GHG_Emissions_on_the_US_Climate.pdf"
# Added Dec 2026 for the Conclusion boxes; checked against their pages on 2026-12-07.
BERRY_SITE = "https://edberry.com/human-co2-emissions-have-little-effect-on-atmospheric-co2/"
ENGELBEEN = "https://www.ferdinand-engelbeen.be/klimaat/co2_origin.html"
ANDREWS20 = "https://sciencepublishinggroup.com/article/10.11648/j.earth.20200904.12"
GPC_BERN = ("https://web.archive.org/web/20250214123338/https://boris.unibe.ch/114178/7/"
            "Grosjean%20et%20al%202018%20%28Global%20and%20Planetary%20Change%29_accepted.pdf")

N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

N.append(("root", "root", None, "Hermann Harde",
  "Human emissions caused only about 15% of the rise in CO2 since industry began; most of the rise is natural.",
  "", RC_HARDE,
  "Human emissions only contribute 15% to the CO2 increase over the Industrial Era.",
  "The question: the carbon dioxide (CO2) in the air has risen by about half since the 1700s; did people cause "
  "that, or is it mostly natural? The claim is Hermann Harde's, from a 2017 paper in the journal Global and Planetary "
  "Change."))

# ---- For: nature's flows dwarf people's ----------------------------------------------
S("f_flows", "root", "Edwin Berry",
  "Nature puts about 95% of the CO2 flowing into the air each year, people about 5%, so people's share of the CO2 in the air must be just as small.",
  "SUBDEBATE", BERRY,
  "The ratio of human to natural CO2 in the atmosphere must equal the ratio of the inflows.",
  "Edwin X. Berry, a peer-reviewed paper in the International Journal of Atmospheric and Oceanic Sciences (Science "
  "Publishing Group), July 2019. The same abstract says the IPCC (the UN's climate science panel) agrees 'human CO2 "
  "is only 5 percent and natural CO2 is 95 percent of the CO2 inflow into the atmosphere', and concludes 'Human CO2 "
  "is insignificant to the increase of CO2 in the atmosphere.'")
C("f_flows_cawley", "f_flows", "Gavin Cawley",
  "How fast CO2 builds up depends on what flows in minus what flows out, not on how big the flows are, so nature's larger flows say nothing about the cause of the rise.",
  "INFERENTIAL", CAWLEY,
  "However the rate at which atmospheric concentrations rise or fall depends on the net difference between fluxes into and out of the atmosphere, rather than their total volume, and so the long term rise is essentially independent of the residence time.",
  "Gavin Cawley, School of Computing Sciences, University of East Anglia, a peer-reviewed paper in Energy & Fuels, "
  "October 2011 (author's copy). It answers Robert Essenhigh's 2009 paper in the same journal, which made the same "
  "argument from nature's large flows and the short time a molecule stays in the air; it comes before Berry's paper "
  "but answers his point. 'Fluxes' are flows of carbon. No reply from Essenhigh, and no peer-reviewed reply from "
  "Berry to this point, was found.")
C("f_flows_berry", "f_flows_cawley", "Edwin Berry",
  "Nature taking back people's CO2 says nothing about how much CO2 nature itself gives off: nature sets its own amount, however much it takes back.",
  "INFERENTIAL", BERRY_SITE,
  "However, absorption of human CO2 has no bearing whatsoever on how much natural CO2 flows into the atmosphere.",
  "Berry's answer to this point, in the same 2019 paper (section 6.3, where he answers the IPCC's version of it; "
  "read in the copy on his own site, since the journal's file needs a code). He goes on: 'Nature can set its inflow "
  "as it pleases, no matter how much human inflow nature absorbs.' The paper cites Cawley's 2011 paper and says of "
  "it, in section 6.4, 'all Cawley's equations after his (3) are wrong'.")
C("f_flows_engelbeen", "f_flows_berry", "Ferdinand Engelbeen",
  "Nature swaps huge amounts of CO2 with the air, but the swaps add nothing on balance: nearly all of the rise comes from people, even though many of their molecules get swapped for nature's.",
  "INFERENTIAL", BERRY_SITE + "#comment_67171",
  "That is the result of the residence time: while (near) 100% of the increase in mass is caused by humans, a large part is replaced by natural CO2 by the huge natural exchanges, which don’t add any net CO2 mass to the atmosphere…",
  "Ferdinand Engelbeen, a Belgian climate skeptic who writes about where the extra CO2 comes from, in a comment under "
  "Berry's own paper on Berry's site, June 2019; a reader's comment, not a paper. He and Berry argued it out there; "
  "Engelbeen ended 'I fear that we don’t come to an agreement'. (Added Dec 2026.)")

# ---- For: a CO2 molecule stays in the air only about four years -------------------------
S("f_res", "root", "Hermann Harde",
  "A CO2 molecule stays in the air only about 4 years on average, so human CO2 is soon swapped out: only 4.3% of today's CO2 is from people.",
  "SUBDEBATE", RC_HARDE,
  "The average residence time of CO2 in the atmosphere is found to be 4 years.",
  "Another of the key conclusions of Harde's 2017 paper, 'Scrutinizing the carbon cycle and CO2 residence time in "
  "the atmosphere' (he is at Helmut Schmidt University, Hamburg). The paper is paywalled and the publisher's page "
  "could not be opened, so it and the topic are quoted as RealClimate listed the paper's conclusions word for word "
  "on 25 February 2017; the list also says 'The anthropogenic fraction of CO2 in the atmosphere is only 4.3%' "
  "(made by people). The 'residence time' is how long a single molecule stays in the air, on average, before the "
  "ocean or plants take it up and another molecule replaces it.")
C("f_res_kohler", "f_res", "Peter Köhler",
  "A molecule stays years, but an added amount of CO2 takes centuries to millennia to be removed; so even a rise caused wholly by people would be made mostly of swapped-in natural molecules.",
  "DEFINITIONAL", KOEHLER,
  "Given this difference between the residence time (years) and adjustment time (centuries to millennia) we would also not expect an enhancement in atmospheric CO2 to be entirely composed of molecules of directly anthropogenic origin, even if the cause for such an enhancement were entirely anthropogenic.",
  "Peter Köhler (Alfred Wegener Institute) with Judith Hauck, Christoph Völker, Dieter Wolf-Gladrow, Martin Butzin, Joshua Halpern, Ken Rice and "
  "Richard Zeebe, a comment on Harde's paper in the same journal, online September 2017, print May 2018 (co-author "
  "Zeebe's copy). The 'adjustment time' is how long it takes for an extra amount of CO2 to be taken back out of the "
  "air. They also find the share of human CO2 staying in the air in Harde's scheme 'a factor of 6.6 smaller' than in "
  "inventories backed by observations, and ask that the paper 'be withdrawn by the author, editor or publisher'.")
S("f_res_archer", "f_res_kohler", "David Archer",
  "Carbon-cycle models agree that 20-35% of an added amount of CO2 is still in the air after the ocean has taken up what it can, which takes 2 to 20 centuries.",
  "EVIDENTIAL", "https://experts.umn.edu/en/publications/atmospheric-lifetime-of-fossil-fuel-carbon-dioxide/",
  "The models agree that 20-35% of the CO2 remains in the atmosphere after equilibration with the ocean (2-20 centuries).",
  "David Archer and co-authors, 'Atmospheric Lifetime of Fossil Fuel Carbon Dioxide', a peer-reviewed review in the "
  "Annual Review of Earth and Planetary Sciences, 2009, comparing carbon-cycle models (abstract on the University of "
  "Minnesota's page). It comes before Harde's paper but backs the point that an added amount lasts far longer than "
  "a molecule does.")
C("f_res_harde19", "f_res_kohler", "Hermann Harde",
  "Compared with observations, a model in which warmer temperatures release more natural CO2 fits best: temperature, not people, mainly drives the rise.",
  "INFERENTIAL", HARDE19,
  "We show that this approach is in agreement with all observations, and under this premise not really human activities are responsible for the observed CO2 increase and the expected temperature rise in the atmosphere, but just opposite the temperature itself dominantly controls the CO2 increase.",
  "Hermann Harde, 'What Humans Contribute to Atmospheric CO2: Comparison of Carbon Cycle Models with Observations', "
  "Earth Sciences (Science Publishing Group), June 2019; it cites Köhler et al. It appeared in another journal after "
  "Global and Planetary Change rejected his reply to them (see the thread on what the journal did). The abstract goes "
  "on: 'Therefore, not CO2 but primarily native impacts are responsible for any observed climate changes.' David "
  "Andrews's 2020 paper below names it.")
C("f_res_andrews20", "f_res_harde19", "David Andrews",
  "The amount of carbon-14 in the air is still over 30% above its 1950 level and has started to rise again; only its share of all the carbon keeps falling, because fossil CO2 dilutes it.",
  "EVIDENTIAL", ANDREWS20,
  "The data show that 14C concentrations remain over 30% above 1950 values, and have begun to increase, even as ∆14C continues to fall.",
  "David Evans Andrews, 'Correcting an Error in Some Interpretations of Atmospheric 14C Data', Earth Sciences "
  "(Science Publishing Group), August 2020, the paper in the isotope thread; it names Harde's 2017 and 2019 papers "
  "and Berry's 2019 paper. Carbon-14 is a rare, slightly radioactive form of carbon; nuclear bomb tests in the 1950s "
  "and 1960s added a pulse of it to the air. The next sentence: 'This confirms the prediction of a conventional "
  "model of the carbon cycle.' (Added Dec 2026.)")
C("f_res_hs14", "f_res_andrews20", "Harde & Salby",
  "The extra carbon-14 from 1960s bomb tests left the air within about 10 years, which shows added CO2 is removed in years, not centuries.",
  "EVIDENTIAL", HS21,
  "The long-term decline of anomalous 14CO2 reveals an effective absorption time of about 10 years.",
  "Hermann Harde and Murry Salby, 'What Controls the Atmospheric CO2 Level?', Science of Climate Change, August 2021 "
  "(the journal's own copy; it lists one reviewer, T. V. Segalstad). Murry Salby was formerly at Macquarie University, "
  "Sydney. The paper names Andrews 2020 and says its own results 'eviscerate unqualified claims that were advanced "
  "by Andrews 2020'. David Andrews answered it in a preprint, not peer-reviewed, in April 2022.")
C("f_res_dengler", "f_res_hs14", "Dengler & Reid",
  "Fitting the data from 1950 to 2020, people's emissions do control the extra CO2, but half of an added amount is gone in about 42 years, and none of it stays for ever.",
  "EVIDENTIAL", "https://www.mdpi.com/2073-4433/14/3/566",
  "Therefore, the anthropogenic emissions are indeed a key control knob of the resulting excess CO2 concentration in the atmosphere, but the data lead us to a relatively short half-life time of approx. 42 years, with no “eternal” CO2 remaining beyond the natural equilibrium level.",
  "Joachim Dengler and John Reid, both listed as independent researchers, 'Emissions and CO2 Concentration—An "
  "Evidence Based Approach', a peer-reviewed paper in Atmosphere (MDPI), 16 March 2023: the last sentence of its "
  "appendix on Harde's 2017 paper and its critics. The same appendix says 'Harde’s approach to solve the equation in "
  "question is flawed, however.' It does not name Harde and Salby's 2021 paper. 'Anthropogenic' means made by "
  "people. (Added Dec 2026.)")

# ---- For: CO2 changes follow temperature changes ------------------------------------------
S("f_temp", "root", "Humlum, Stordahl & Solheim",
  "Since 1980, changes in CO2 have followed changes in temperature by about 9 to 12 months, so temperature looks like the driver, not the other way round.",
  "SUBDEBATE", HUMLUM,
  "The maximum positive correlation between CO2 and temperature is found for CO2 lagging 11–12months in relation to global sea surface temperature, 9.5–10months to global surface air temperature, and about 9months to global lower troposphere temperature.",
  "Ole Humlum, Kjell Stordahl and Jan-Erik Solheim, 'The phase relation between atmospheric carbon dioxide and "
  "global temperature', a peer-reviewed paper in Global and Planetary Change, January 2013 (abstract from the UN FAO "
  "AGRIS index; the paper is paywalled). They compared month-to-month changes in CO2 with changes in temperature. "
  "The abstract grants that ocean temperatures 'do not explain all observed changes'. The comments below describe "
  "its conclusion: that the CO2 change since 1980 is natural.")
C("f_temp_mb", "f_temp", "Masters & Benestad",
  "The paper's conclusions come from errors of method and from missing El Niño's effect on how CO2 swings from year to year.",
  "EVIDENTIAL", "https://manuscript.isc.ac/Inventory/10/2368996.htm",
  "We show that these conclusions stem from methodological errors and from not recognizing the impact of the El Niño–Southern Oscillation on inter-annual variations in atmospheric CO2.",
  "Troy Masters and Rasmus Benestad, a comment in the same journal, July 2013 (abstract from the ISC index). El "
  "Niño is the warm phase of a Pacific ocean swing that lifts global temperature and CO2 growth for a year or so. "
  "Their summary of the paper: it 'suggests that much of the increase in atmospheric CO2 concentration since 1980 "
  "results from changes in ocean temperatures, rather than from the burning of fossil fuels'.")
S("f_temp_wang", "f_temp_mb", "Wang et al.",
  "From 1959 to 2011, the year-to-year speed-ups and slow-downs in how fast CO2 grows closely follow the temperature of tropical land.",
  "EVIDENTIAL", "https://pmc.ncbi.nlm.nih.gov/articles/PMC3740858/",
  "Here we show a strong and persistent coupling (r2 ≈ 0.50) between interannual variations of the CO2 growth rate and tropical land–surface air temperature during 1959 to 2011, with a 1 °C tropical temperature anomaly leading to a 3.5 ± 0.6 Petagrams of carbon per year (PgC/y) CO2 growth-rate anomaly on average.",
  "Weile Wang and co-authors, with NASA among their institutions, 'Variations in atmospheric CO2 growth rates "
  "coupled with tropical temperature', Proceedings of the National Academy of Sciences, July 2013 (open copy on "
  "PubMed Central; checked from a saved copy, since the page asked for a robot check). Its abstract opens by naming "
  "El Niño as an important driver of these year-to-year swings. It is about the swings, not the long rise. "
  "(Added Dec 2026.)")
C("f_temp_rich", "f_temp", "Mark Richardson",
  "Comparing month-to-month changes strips out the long-term rise, so the method can't show the rise is natural; the same data show people's emissions explain all of it.",
  "EVIDENTIAL", "https://manuscript.isc.ac/Inventory/10/2369016.htm",
  "However, their use of differentiated time series removes long term trends such that the presented results cannot support this conclusion.",
  "Mark Richardson, a comment in the same journal, August 2013 (abstract from the ISC index). 'Differentiated' "
  "series are the changes from one month to the next rather than the levels. With the same data sources, he writes, "
  "'this conclusion violates conservation of mass' and 'human emissions explain the entire observed long term "
  "trend'.")
C("f_temp_kern", "f_temp", "Kern & Leuenberger",
  "The authors ignored the carbon isotopes and the falling oxygen, which show fossil fuel burning is the main source; and if the ocean gave off CO2, why is it turning more acidic?",
  "EVIDENTIAL", "https://agris.fao.org/search/es/records/65dfb2034c5aef494fe45f0d",
  "The authors have obviously ignored the reconstructed and directly measured carbon isotopic trends of atmCO2 (both δ13C, and radiocarbon dilution) and the declining O2/N2 ratio, although these parameters provide solid evidence that fossil fuel combustion is the major source of atmCO2 increase throughout the Industrial Era.",
  "Zoltán Kern and Markus Leuenberger, a comment titled '...: Isotopes ignored', in the same journal, October 2013 "
  "(abstract from the AGRIS index). 'atmCO2' is CO2 in the air. They ask 'what could be the sink for fossil fuel CO2 "
  "emissions, if neither the atmosphere nor the ocean – as suggested by the authors – plays a role?' The isotope and "
  "oxygen lines have their own threads. No reply from Humlum and colleagues in the journal was found.")
C("f_temp_engelbeen", "f_temp", "Ferdinand Engelbeen",
  "The yearly changes in temperature show no long-term trend, while the yearly rise in CO2 keeps growing, so temperature can explain the wiggles but not the rise.",
  "INFERENTIAL", ENGELBEEN,
  "More important than the lag is the fact that there is no trend in the derivative of the temperature, while there is a trend in the CO2 rate of change.",
  "Ferdinand Engelbeen, a Belgian climate skeptic who writes about where the extra CO2 comes from, on his own page "
  "'Origin of the recent CO2 increase in the atmosphere' (first posted 2007, last updated 11 October 2022); not "
  "peer-reviewed. The 'derivative' is the change from one year to the next. On the same page: 'The temperature "
  "derivative shows no trend, thus is not the cause of the exponential increase in the atmosphere.' "
  "(Added Dec 2026.)")

# ---- For: old chemical measurements --------------------------------------------------------
S("f_beck", "root", "Ernst-Georg Beck",
  "Chemical measurements of the air since 1812 show CO2 rising and falling with temperature, with a peak above 400 ppm around 1942, not a steady climb.",
  "SUBDEBATE", BECK,
  "Since 1812, the CO2 concentration in northern hemispheric air has fluctuated exhibiting three high level maxima around 1825, 1857 and 1942 the latter showing more than 400 ppm.",
  "Ernst-Georg Beck, '180 Years of Atmospheric CO2 Gas Analysis by Chemical Methods', Energy & Environment, March "
  "2007 (abstract on RePEc; the paper is paywalled). ppm is parts per million, the share of the air that is CO2. "
  "The same abstract says the old chemical data 'reveal that changes in CO2 track changes in temperature' and that "
  "'Chemical methods were discredited as unreliable choosing only few which fit the assumption of a climate CO2 "
  "connection.'")
C("f_beck_meijer", "f_beck", "Harro Meijer",
  "Air sampled a couple of metres above the ground never shows the global background level, because local plants and soil swamp it, and that is where Beck's old measurements were taken.",
  "EVIDENTIAL", EE_COMMENTS,
  "At an elevation of only 2 meters, one will never observe background concentration (unless in vast, completely source/sink free areas such as deserts or polar ice caps), but at higher elevations (say >40 meters) one can get close.",
  "Harro Meijer (University of Groningen), a comment in the same journal, 2007 (the university's copy). He goes on: "
  "'At much lower elevations, such as all the measurements used in the article, however, this is doomed to fail.' "
  "He calls the paper's conclusions wrong because they rest on 'poor understanding of the atmosphere'.")
S("f_beck_engelbeen", "f_beck_meijer", "Ferdinand Engelbeen",
  "Most of the old readings that show a peak around 1943 were taken in places unfit for measuring the background air, so they can't show the global level.",
  "AGREES", "https://www.ferdinand-engelbeen.be/klimaat/beck_data.html",
  "Besides the quality of the measurements themselves, the biggest problem is that most of the data which show a peak around 1943 are taken at places which were completely unsuitable for background measurements.",
  "Ferdinand Engelbeen, a Belgian climate skeptic who writes about where the extra CO2 comes from, on his own page "
  "about Beck's data (first posted 25 October 2008); not peer-reviewed. His conclusion opens: 'While I respect the "
  "amount of work done by Beck to look at the historical data, I only can disagree to a large extent with his "
  "conclusions.' (Added Dec 2026.)")
C("f_beck_keeling", "f_beck", "Ralph Keeling",
  "The old readings swing far too much from place to place and hour to hour to show the global level, and a jump to 400 ppm in the 1940s would need 233 billion tonnes of carbon from nowhere.",
  "EVIDENTIAL", EE_COMMENTS,
  "As Keeling grasped already in 1957—before he had shown that CO2 was increasing—the earlier chemical measurements exhibit far too much geographic and short-term temporal variability to plausibly be representative of the background.",
  "Ralph Keeling, a comment in the same issue of the journal, 2007 (the same copy). 'Keeling' in his sentence is "
  "Charles David Keeling, who began the modern CO2 measurements in the 1950s. He adds: 'To drive an increase of "
  "this magnitude globally requires the release of 233 billion metric tons of carbon to the atmosphere', and of "
  "where it came from: 'He offered none.' No reply from Beck in the journal was found.")
C("f_beck_bastos", "f_beck", "Bastos et al.",
  "Air trapped in Antarctic ice shows CO2 stalled in the 1940s, even though fossil fuel use did not fall.",
  "EVIDENTIAL", "https://bg.copernicus.org/articles/13/4877/2016/",
  "The high-resolution CO2 record from Law Dome ice core reveals that atmospheric CO2 concentration stalled during the 1940s (so-called CO2 plateau).",
  "Ana Bastos and co-authors, 'Re-evaluating the 1940s CO2 plateau', a peer-reviewed paper in Biogeosciences, "
  "September 2016. Law Dome is in Antarctica; its ice-core record is the one in the ice-core thread. The abstract "
  "goes on: 'Since the fossil-fuel emissions did not decrease during the period, this stalling implies the "
  "persistence of a strong sink' (something taking CO2 up). (Added Dec 2026.)")

# ---- Against: the rise is human-caused (common ground) --------------------------------------
C("g_human", "root", "IPCC",
  "The rise in CO2 since before industry is, without doubt, caused by human activities.",
  "SUBDEBATE", AR6_CH5,
  "It is unequivocal that the increases in atmospheric carbon dioxide (CO2), methane (CH4) and nitrous oxide (N2O) since the pre-industrial period are caused by human activities.",
  "The Intergovernmental Panel on Climate Change, Sixth Assessment Report, Working Group I, chapter 5 ('Global "
  "Carbon and other Biogeochemical Cycles and Feedbacks'), executive summary, August 2021. The chapter rests this on "
  "'Multiple lines of evidence', which have their own threads here: the bookkeeping, the carbon isotopes, the falling "
  "oxygen, the ocean and the ice cores. Skeptics of other climate claims say the same in their own words below.")
S("g_human_engelbeen", "g_human", "Ferdinand Engelbeen",
  "The bookkeeping proves beyond doubt that human emissions are the main cause of the CO2 rise, at least over the past 60 years.",
  "AGREES", "https://www.ferdinand-engelbeen.be/klimaat/co2_origin.html",
  "The mass balance proves beyond doubt that human emissions are the main cause of the increase of CO2, at least over the past over 60 years.",
  "Ferdinand Engelbeen, on his own website, 'Origin of the "
  "recent CO2 increase in the atmosphere' (first posted 2007, last updated 11 October 2022); not peer-reviewed. The "
  "page is written for skeptics: it opens 'In climate skeptics circles, there is rather much confusion' about CO2 measurements, and concludes "
  "that the evidence shows 'that humans are causing the bulk of the recent increase of CO2'.")
S("g_human_singer", "g_human", "S. Fred Singer",
  "Those who say nature's yearly CO2 is many times people's forget nature's sinks, which held CO2 about steady before people burned fossil fuels.",
  "AGREES", "https://www.americanthinker.com/articles/2012/02/climate_deniers_are_giving_us_skeptics_a_bad_name.html",
  "Another subgroup says that natural annual additions to atmospheric CO2 are many times greater than any human source; they ignore the natural sinks that have kept CO2 reasonably constant before humans started burning fossil fuels.",
  "S. Fred Singer, professor emeritus at the University of Virginia, who counts himself among the skeptics, in a column titled 'Climate Deniers Are Giving Us "
  "Skeptics a Bad Name', American Thinker, 29 February 2012; not peer-reviewed. A 'sink' is anything that takes "
  "CO2 out of the air, such as the ocean or growing plants. On the claim that warming oceans are the source, he "
  "writes that 'isotopic and other evidence destroys their case'.")
S("g_human_spencer", "g_human", "Roy Spencer",
  "The recent rise in CO2 is mostly from people, not from some natural source.",
  "AGREES", "https://www.drroyspencer.com/2019/04/a-simple-model-of-the-atmospheric-co2-budget/",
  "My intent here isn’t to try to prove there is some natural source of CO2 causing the recent rise, as I think it is mostly anthropogenic.",
  "Roy Spencer, who runs the UAH satellite temperature record and argues the climate is not very sensitive to CO2, "
  "on his own blog, 'A Simple Model of the Atmospheric CO2 Budget', 11 April 2019; not peer-reviewed. In an earlier "
  "post (August 2014) he had doubted that the isotope evidence proves fossil fuels are the whole source.")
S("g_human_eschenbach", "g_human", "Willis Eschenbach",
  "Fitting the CO2 level to emissions works with a parameter landing near its expected value: clear evidence the rise is mainly from human emissions.",
  "AGREES", "https://wattsupwiththat.com/2025/04/04/of-emissions-and-co2/",
  "First, for a two-parameter fit between emissions and CO2 level, with one of the fitted parameters coming out very near the expected value, that seems clear evidence that the rise in CO2 levels is MAINLY a result of human emissions.",
  "Willis Eschenbach, in a guest post on the skeptic blog Watts Up With That?, 'Of "
  "Emissions and CO2', 4 April 2025; not peer-reviewed.")
S("g_human_doe", "g_human", "DOE Climate Working Group",
  "Burning fossil fuels, and to a lesser extent cutting forests and making cement, has steadily raised the CO2 in the air.",
  "AGREES", DOE_REPORT,
  "Carbon dioxide emissions from fossil fuel burning (and to a lesser extent deforestation and cement production) have led to steadily increasing CO2 concentrations in the atmosphere, as shown in Fig. 3.1.3.",
  "Section 3.2.2 of 'A Critical Review of Impacts of Greenhouse Gas Emissions on the U.S. Climate', July 2025, a "
  "report for the U.S. Energy Department by five scientists critical of mainstream climate findings: John Christy, "
  "Judith Curry, Steven Koonin, Ross McKitrick and Roy Spencer; a government report, not peer-reviewed. The same "
  "report says land and ocean currently absorb about half of human emissions.")
C("g_human_hs", "g_human", "Harde & Salby",
  "Ruling out the alternatives, the controlling influence on CO2 is not people's emissions.",
  "INFERENTIAL", HS21,
  "Through a diagnosis of exclusion, it provides a clear and unambiguous answer: The controlling influence is not anthropogenic emission.",
  "Harde and Salby, Science of Climate Change, August 2021, the conclusions of the paper in the residence-time "
  "thread. They also write that people 'could actually have contributed no more than about a third of the observed "
  "increase'. No peer-reviewed reply was found; Andrews answered it in a preprint in 2022.")

# ---- Against: the bookkeeping ----------------------------------------------------------------
C("a_budget", "root", "IPCC",
  "Measured since 1958, the air has kept only about half of the CO2 people emitted, so land and ocean are taking CO2 in, not giving it out.",
  "SUBDEBATE", AR6_CH5,
  "Direct observations of CO2 concentrations in the atmosphere, which began in 1958, show that the atmosphere has only retained roughly half of the CO2 emitted by human activities, due to the combustion of fossil fuels and land-use change such as deforestation (FAQ 5.1, Figure 1).",
  "IPCC Sixth Assessment Report, Working Group I, chapter 5, Frequently Asked Question 5.1, August 2021. The same "
  "chapter puts the share of human emissions that stays in the air near 44% for the past six decades. If nature "
  "were adding CO2 on top of people's, the air would have gained more than people emitted, not less.")
S("a_budget_cawley", "a_budget", "Gavin Cawley",
  "If nature were a net source, the rise would be larger than human emissions; it is smaller, so nature has been taking in more carbon than it gives out.",
  "INFERENTIAL", CAWLEY,
  "If the environment were a net source, then the observed rise would exceed anthropogenic emissions (as both the natural environment and anthropogenic emissions would be contributing to the rise), however this is observed not to be the case.",
  "Cawley, Energy & Fuels, October 2011, the paper in the thread on nature's flows. His abstract: 'the natural "
  "environment has acted as a net carbon sink throughout the industrial era' (a sink takes carbon in).")
S("a_budget_gcb", "a_budget", "Global Carbon Budget",
  "In 2015-2024 the CO2 in the air grew by 2.6 ppm a year, which is only half of all human CO2 emissions; ocean and land took up the rest.",
  "EVIDENTIAL", "https://essd.copernicus.org/articles/18/3211/2026/",
  "The atmospheric CO2 growth rate was 5.6 ± 0.02 GtC yr−1 (2.6 ppm) during the decade 2015–2024 (50 % of total CO2 emissions).",
  "Pierre Friedlingstein and many co-authors, 'Global Carbon Budget 2025', the yearly peer-reviewed accounting of "
  "where human carbon goes, Earth System Science Data, May 2026. GtC is billions of tonnes of carbon; ppm is parts "
  "per million. The same paper puts CO2 at about 278 ppm in 1750 and 422.8 ppm in 2024.")
S("a_budget_engelbeen", "a_budget", "Ferdinand Engelbeen",
  "The air keeps only about half of what people emit, which proves nature takes up the other half and is not the cause of the rise.",
  "AGREES", ENGELBEEN,
  "That proves that nature is a sink for the other 50%, not the cause of the increase.",
  "Ferdinand Engelbeen, a Belgian climate skeptic, on the same page as his words in the common-ground thread, in a "
  "list of points read from a graph of emissions, the rise and nature's uptake; not peer-reviewed. The point before "
  "it: 'The trend of the CO2 increase in the atmosphere is around 50% of human emissions.' (Added Dec 2026.)")
S("a_budget_doe", "a_budget", "DOE Climate Working Group",
  "A skeptic report agrees: the CO2 in the air rises by only about half of what people emit, because land and ocean take up the rest.",
  "AGREES", DOE_REPORT,
  "The annual increase in concentration is only about half of the CO2 emitted because land and ocean processes currently absorb “excess” CO2 at a rate approximately 50 percent of the human emissions.",
  "Section 3.2.2 of the July 2025 report for the U.S. Energy Department by five scientists critical of mainstream "
  "climate findings (named in the common-ground thread); a government report, not peer-reviewed. (Added Dec 2026.)")

# ---- Against: the carbon isotopes ------------------------------------------------------------
C("a_iso", "root", "Graven, Keeling & Rogelj",
  "Fossil fuels have no carbon-14 and a little less carbon-13 than the air, so burning them dilutes both in the air's CO2, and both have been falling.",
  "SUBDEBATE", "https://pmc.ncbi.nlm.nih.gov/articles/PMC7757245/",
  "As fossil fuels are slightly depleted in 13C and entirely depleted in 14C, the burning of fossil fuels increases 12CO2 at a faster relative rate than 13CO2 and 14CO2.",
  "Heather Graven, Ralph Keeling and Joeri Rogelj, 'Changes to Carbon Isotopes in Atmospheric CO2 Over the "
  "Industrial Era and Into the Future', Global Biogeochemical Cycles, November 2020 (open copy). Isotopes are forms "
  "of carbon of different weight: carbon-12 is common, carbon-13 rare, carbon-14 rarer and slightly radioactive, "
  "gone from fossil fuels after millions of years underground. The paper calls this dilution 'The Suess Effect', "
  "first measured by Hans Suess in tree rings in 1955.")
S("a_iso_singer", "a_iso", "S. Fred Singer",
  "Whatever the ice ages show, the carbon isotopes rule out warming oceans as the source of the 20th-century CO2 rise.",
  "AGREES", "https://www.americanthinker.com/articles/2012/02/climate_deniers_are_giving_us_skeptics_a_bad_name.html",
  "While this fact is a good argument against the story put forth by Al Gore, it does not apply to the 20th century: isotopic and other evidence destroys their case.",
  "S. Fred Singer, a skeptic, in the same American Thinker column as his words in the common-ground thread, 29 "
  "February 2012; not peer-reviewed. 'This fact' is that in the ice cores temperature changed before CO2; 'their "
  "case' is that of skeptics who say warming oceans gave off the extra CO2. (Added Dec 2026.)")
S("a_iso_ipcc", "a_iso", "IPCC",
  "Measured carbon-13 in the air's CO2 keeps falling, because CO2 from fossil fuels is low in carbon-13.",
  "EVIDENTIAL", AR6_CH5,
  "Second, measurements of the stable carbon isotope in the atmosphere (d13C–CO2) are more negative over time because CO2 from fossil fuels extracted from geological storage is depleted in 13C (Figure 5.6c; Rubino et al., 2013; Keeling et al., 2017).",
  "IPCC Sixth Assessment Report, Working Group I, chapter 5, section 5.2.1, August 2021, the second of its lines of "
  "evidence. 'd13C' measures carbon-13 against a standard; 'more negative' means less carbon-13. The next line in "
  "the same paragraph covers carbon-14, which is also falling.")
S("a_iso_engelbeen", "a_iso", "Ferdinand Engelbeen",
  "Burning fossil fuels has diluted the carbon-14 in the air, just as it has the carbon-13.",
  "AGREES", ENGELBEEN,
  "Just as is the case for 13C, the amount of CO2 released from fossil fuel burning diluted the 14C content of the atmosphere.",
  "Ferdinand Engelbeen, a Belgian climate skeptic, on the same page, in its section on carbon-14; not peer-reviewed. "
  "He adds that fossil fuels are millions of years old, so 'there is no measurable 14C anymore left' in them. "
  "(Added Dec 2026.)")
C("a_iso_berry", "a_iso", "Edwin Berry",
  "Carbon-14 from bomb tests shows CO2 leaving the air on a steady 16.5-year time scale, so human CO2 can't build up much.",
  "EVIDENTIAL", BERRY,
  "The Physics Model shows the 14CO2 e-time is a constant 16.5 years.",
  "Berry, July 2019, the paper in the thread on nature's flows. An 'e-time' is the time for an excess to shrink to "
  "about a third (by a factor of e, about 2.7). From it the abstract concludes 'Present human CO2 inflow produces a "
  "balance level of about 18 ppm.'")
C("a_iso_andrews", "a_iso_berry", "David Andrews",
  "The carbon-14 ratio is back near its pre-bomb value only because fossil CO2 diluted it; the amount of carbon-14 in the air has not gone back down.",
  "DEFINITIONAL", "https://sciencepublishinggroup.com/article/10.11648/j.earth.20200904.12",
  "They erroneously interpret the present recovery of ∆14C to near its pre bomb test value as evidence that atmospheric 14C concentration has returned to its earlier value.",
  "David Evans Andrews, 'Correcting an Error in Some Interpretations of Atmospheric 14C Data', Earth Sciences "
  "(Science Publishing Group, Berry's publisher), August 2020. '∆14C' is the ratio of carbon-14 to other carbon; "
  "atmospheric nuclear testing in the 1950s and 1960s 'nearly doubled atmospheric 14C'. Berry answered in a "
  "preprint, not peer-reviewed (July 2020), calling the paper an 'attack on a paper by Berry'; no peer-reviewed "
  "reply was found.")

# ---- Against: the falling oxygen -------------------------------------------------------------
C("a_oxy", "root", "IPCC",
  "Oxygen in the air is falling: burning each carbon atom uses up 1.17 to 1.98 oxygen molecules, which shows the extra CO2 comes from burning.",
  "SUBDEBATE", AR6_CH5,
  "Third, measurements of the d(O2/N2) ratio show a declining trend because for every molecule of carbon burned, 1.17 to 1.98 molecules of oxygen (O2) is consumed (Figure 5.6d; Ishidoya et al., 2012; Keeling and Manning, 2014).",
  "IPCC Sixth Assessment Report, Working Group I, chapter 5, section 5.2.1, August 2021, the third line of evidence. "
  "'d(O2/N2)' tracks the ratio of oxygen to nitrogen in the air; nitrogen hardly changes, so it shows the oxygen "
  "level. CO2 given off by a warming ocean would not use up oxygen. No published challenge to this line from the "
  "other side was found.")
S("a_oxy_ipcc", "a_oxy", "IPCC",
  "Together the carbon-13, carbon-14 and oxygen records show the CO2 increase comes from combustion, that is, burning.",
  "EVIDENTIAL", AR6_CH5,
  "These three lines of evidence confirm unambiguously that the atmospheric increase of CO2 is due to an oxidative process (i.e., combustion).",
  "The sentence that follows in the same paragraph of section 5.2.1. An 'oxidative process' is one that uses up "
  "oxygen, as burning does.")
S("a_oxy_engelbeen", "a_oxy", "Ferdinand Engelbeen",
  "The oxygen records show the ocean and plants both take up CO2 on balance, which leaves fossil fuel burning as the only fast source.",
  "AGREES", ENGELBEEN,
  "This doesn't directly prove that all the CO2 increase in the atmosphere is from fossil fuel burning, but as both the oceans and vegetation show a net uptake, and other sources are much slower and/or smaller (rock weathering, volcanic out-gassing,...): There is only one fast possible source: fossil fuel burning.",
  "Ferdinand Engelbeen, a Belgian climate skeptic, on the same page, at the end of its section 'The oxygen use'; "
  "not peer-reviewed. (Added Dec 2026.)")

# ---- Against: the ocean is gaining carbon ------------------------------------------------------
C("a_ocean", "root", "IPCC",
  "The surface ocean has absorbed about a quarter of all the CO2 people emitted: it is taking carbon in, not releasing it.",
  "SUBDEBATE", AR6_CH5,
  "The surface ocean has absorbed a quarter of all anthropogenic CO2 emissions, mainly through physical–chemical processes (McKinley et al., 2016; Gruber et al., 2019b; Friedlingstein et al., 2020).",
  "IPCC Sixth Assessment Report, Working Group I, chapter 5, section 5.3, August 2021. This answers the idea that "
  "warmer oceans are giving off the extra CO2: the ocean as a whole is gaining carbon. No published challenge to "
  "the ocean's uptake from the other side was found; the claim that ocean temperature drives the rise is in its own "
  "thread.")
S("a_ocean_ph", "a_ocean", "IPCC",
  "That uptake is turning seawater more acidic, lowering its pH, which only happens if CO2 is going into the ocean.",
  "EVIDENTIAL", AR6_CH5,
  "This CO2 uptake is driving changes in seawater chemistry that result in the decrease of pH and associated reductions in the saturation state of calcium carbonate, which is a constituent of skeletons or shells of a variety of marine organisms.",
  "The same section, August 2021. pH measures acidity: lower is more acidic. CO2 dissolving in water makes a weak "
  "acid, so an ocean giving off CO2 would turn less acidic, not more.")
S("a_ocean_ph_doe", "a_ocean_ph", "DOE Climate Working Group",
  "A skeptic report agrees: as CO2 in the air rose, the oceans took in more, lowering their pH.",
  "AGREES", DOE_REPORT,
  "As CO2 concentrations in the atmosphere increased, the oceans absorbed more, which decreases their pH.",
  "The July 2025 report for the U.S. Energy Department by five scientists critical of mainstream climate findings, "
  "in its section on the oceans; a government report, not peer-reviewed. (Added Dec 2026.)")
S("a_ocean_engelbeen", "a_ocean", "Ferdinand Engelbeen",
  "The carbon dissolved in the surface ocean keeps increasing, so the extra CO2 is going into the ocean, not coming out of it.",
  "AGREES", ENGELBEEN,
  "Thus the increase of atmospheric CO2 is going into the oceans, not reverse.",
  "Ferdinand Engelbeen, a Belgian climate skeptic, on the same page, in its section on the ocean; not "
  "peer-reviewed. The sentence before: 'But we see the reverse trend: DIC is increasing over time' (DIC is the "
  "carbon dissolved in seawater). (Added Dec 2026.)")

# ---- Against: the ice cores ----------------------------------------------------------------------
C("a_ice", "root", "IPCC",
  "Air trapped in ice shows CO2 is now higher than at any time in the last 800,000 years: 409.9 ppm in 2019.",
  "SUBDEBATE", AR6_CH5,
  "Current atmospheric concentrations of the three GHGs are higher than at any point in the last 800,000 years, and in 2019 reached 409.9 parts per million (ppm) of CO2, 1866.3 parts per billion (ppb) of CH4, and 332.1 ppb of N2O (very high confidence).",
  "IPCC Sixth Assessment Report, Working Group I, chapter 5, executive summary, August 2021. GHGs are greenhouse "
  "gases. The record comes from bubbles of old air sealed in Antarctic ice. Natural swings over the ice ages did "
  "happen, but within a range far below today's level.")
C("a_ice_jaw", "a_ice", "Zbigniew Jaworowski",
  "Ice-core gas records are unreliable: their readings rest on rejecting some results and on ignoring how gases shift in the ice, so they can't show the past air.",
  "EVIDENTIAL", "https://agris.fao.org/search/en/records/647759d25eb437ddff7665e5",
  "Thus, they are not suitable for reconstruction of the composition of pre-industrial and ancient atmosphere.",
  "Zbigniew Jaworowski, 'Ancient atmosphere - Validity of ice records', a peer-reviewed paper in Environmental "
  "Science and Pollution Research, 1994 (abstract from the AGRIS index). The sentence before: the ice-core data 'are "
  "sometimes based on rejection of analytical results, and often on assumptions disregarding gas fractionation "
  "processes' (gases separating as the snow packs into ice). It comes before the IPCC report but disputes the record "
  "it rests on.")
C("a_ice_eth", "a_ice_jaw", "Etheridge et al.",
  "How the gases shift in the packed snow above the ice was measured directly, and the Law Dome ice-core CO2 record overlaps direct measurements of the air for up to 20 years.",
  "EVIDENTIAL", LAW_DOME,
  "The effects of diffusion in the firn on the CO2 mixing ratio and age of the ice core air were determined by analyzing air sampled from the surface down to the bubble close-off depth.",
  "D. M. Etheridge and co-authors, 'Natural and anthropogenic changes in atmospheric CO2 over the last 1000 years "
  "from air in Antarctic ice and firn', Journal of Geophysical Research, 1996 (abstract in NOAA's data file for "
  "the record). 'Firn' is old packed snow above the ice. The abstract also says 'The CO2 data overlap with the "
  "record from direct atmospheric measurements for up to 20 years' and puts pre-industrial CO2 at 275-284 ppm. It "
  "does not name Jaworowski. No peer-reviewed reply from Jaworowski was found.")
C("a_ice_engelbeen", "a_ice_jaw", "Ferdinand Engelbeen",
  "Going through Jaworowski's objections one by one, too many are out of date, physically impossible, or built on wrong ages for the ice.",
  "EVIDENTIAL", "https://www.ferdinand-engelbeen.be/klimaat/jaworowski.html",
  "Too many of the objections made by Jaworowsky are either completely outdated, physically impossible (even the reverse of what he alleges) or based on wrong age data.",
  "Ferdinand Engelbeen, a Belgian climate skeptic who writes about where the extra CO2 comes from, on his own page "
  "answering Jaworowski's objections (first posted 1 November 2008, last updated 23 November 2022); not "
  "peer-reviewed. This sentence spells the name 'Jaworowsky'. (Added Dec 2026.)")
S("a_ice_luthi", "a_ice", "Lüthi et al.",
  "The deepest ice cores put CO2 between 172 and 300 ppm for the 800,000 years before industry.",
  "EVIDENTIAL", "https://pubmed.ncbi.nlm.nih.gov/18480821/",
  "We report the lowest carbon dioxide concentration measured in an ice core, which extends the pre-industrial range of carbon dioxide concentrations during the late Quaternary by about 10 p.p.m.v. to 172-300 p.p.m.v.",
  "Lüthi and co-authors, 'High-resolution carbon dioxide concentration record 650,000–800,000 years before "
  "present', Nature, May 2008 (abstract on PubMed). 'p.p.m.v.' is parts per million by volume; the 'late "
  "Quaternary' here is the last 800,000 years. They find CO2 'strongly correlated with Antarctic temperature "
  "throughout eight glacial cycles'.")

# ---- What the journal did ------------------------------------------------------------------------
C("j_editors", "root", "Global and Planetary Change editors",
  "The journal's editors: the paper's peer review failed, but nothing unethical was found, so they kept it published to stimulate discussion.",
  "SUBDEBATE", RW,
  "It was also felt that although the implementation of the peer review of this paper had failed, no unethical action has been found in its publication.",
  "The editors and publisher of Global and Planetary Change, in an addendum to a 'Commentary' by three members of "
  "its editorial board, Martín Grosjean, Joël Guiot and Zicheng Yu, printed with Köhler et al.'s comment (online "
  "April 2018). The journal's own page asks for a CAPTCHA, so the words are as quoted by Retraction Watch, 23 April "
  "2018 (the accepted version is also on the University of Bern's repository). It reports that none of the reviewers Harde suggested could 'be "
  "considered an expert or authority', that three further experts reviewed Köhler's comment and 'supported the "
  "fundamental concerns raised', and that the journal chose not to retract but to 'let it remain to stimulate "
  "further discussion about such a highly charged and contentious topic'.")
C("j_board", "j_editors", "Grosjean, Guiot & Yu",
  "The three board members who looked into it: the outside experts found the paper is not a real alternative view in an open debate.",
  "AUTHORITY", GPC_BERN,
  "Most importantly, the expert reviewers clarified that Harde (2017) does not contribute to a seemingly open scientific debate or provides an alternative view.",
  "Martín Grosjean (University of Bern), Joël Guiot and Zicheng Yu, members of the journal's editorial board, in "
  "their Commentary in the same document, April 2018 (the accepted version on the University of Bern's repository, "
  "archived copy). The next sentence quotes the reviewers: the paper '…contains many mistakes, misconceptions and "
  "omissions and ignores a vast body of scholarly literature on the subject'. (Added Dec 2026.)")
C("j_kohler", "j_editors", "Peter Köhler",
  "Köhler: it is disappointing how little his group's comment achieved, since the paper was not retracted.",
  "NORMATIVE", RW,
  "When we asked Köhler if he agreed with the journal’s decision not to retract, he said it is somewhat “disappointing how little we achieved by our comment.”",
  "Peter Köhler, who led the comment in the residence-time thread, asked by Retraction Watch whether he agreed with "
  "the decision not to retract, 23 April 2018. (Added Dec 2026.)")
C("j_harde", "j_editors", "Hermann Harde",
  "Harde: his reply to Köhler was rejected on the advice of two reviewers, and he never got a chance to answer them.",
  "NORMATIVE", RW,
  "On 2 October, 2017, the editor informed me that reviewers had advised against publishing the Reply and therefore he must reject it.",
  "Hermann Harde, in reader comments under Retraction Watch's article, 29 April 2018; not peer-reviewed. He writes "
  "that 'Attached were two, not three reviewer reports' and 'I never had a chance to respond on any claims or wrong "
  "interpretations of the reviewers', and quotes the editors' reason: his reply 'did not add any significant "
  "information'. His answer to Köhler appeared in 2019 in another journal (the residence-time thread). No answer "
  "from the editors to his comments was found.")

CAMP = {
    "Hermann Harde": "skeptic", "Edwin Berry": "skeptic", "Harde & Salby": "skeptic",
    "Humlum, Stordahl & Solheim": "skeptic", "Ernst-Georg Beck": "skeptic", "Zbigniew Jaworowski": "skeptic",
    "Ferdinand Engelbeen": "skeptic", "S. Fred Singer": "skeptic", "Roy Spencer": "skeptic",
    "Willis Eschenbach": "skeptic", "DOE Climate Working Group": "skeptic",
    "Gavin Cawley": "mainstream", "Peter Köhler": "mainstream", "David Archer": "mainstream",
    "Masters & Benestad": "mainstream", "Mark Richardson": "mainstream", "Kern & Leuenberger": "mainstream",
    "Harro Meijer": "mainstream", "Ralph Keeling": "mainstream", "IPCC": "mainstream",
    "Global Carbon Budget": "mainstream", "Graven, Keeling & Rogelj": "mainstream", "David Andrews": "mainstream",
    "Etheridge et al.": "mainstream", "Lüthi et al.": "mainstream",
    "Global and Planetary Change editors": "neutral",
    # Added Dec 2026.
    "Dengler & Reid": "neutral", "Wang et al.": "mainstream", "Bastos et al.": "mainstream",
    "Grosjean, Guiot & Yu": "neutral",
}

# ---- Conclusion (debate.Claim.conclusion) for every subdebate; see conclusions.py (Dec 2026) -----
from conclusions import check as check_conclusion
CONCLUSION = {
  "f_flows":
    "They agree: each year nature gives off far more CO2 than people do, about 95% against 5%.\n"
    "They still disagree: Berry says people's share of the CO2 in the air must then be just as small. Cawley says "
    "the level rises by what goes in minus what comes out, and nature takes out more than it gives off.\n"
    "It comes down to (on the record): Engelbeen, a climate skeptic like Berry, told him that nature's huge swaps "
    "add nothing on balance, and nearly all of the rise comes from people. Singer, another skeptic, wrote that "
    "those who cite nature's big yearly flows forget nature's sinks.",
  "f_res":
    "They agree: a single CO2 molecule stays in the air only a few years before it is swapped for another one.\n"
    "They still disagree: how fast an added amount of CO2 fades. Harde and Salby say about 10 years, from the bomb "
    "carbon-14. Köhler's group says centuries, and Andrews says the bomb carbon-14 is still over 30% above its 1950 "
    "level.\n"
    "It comes down to (on the record): an independent check in 2023, by Dengler and Reid, found people's emissions "
    "do control the extra CO2. Half of an added amount fades in about 42 years: far longer than 4 years, far "
    "shorter than centuries.",
  "f_temp":
    "They agree: from one year to the next, how fast CO2 grows rises and falls with temperature.\n"
    "They still disagree: Humlum's group says this makes temperature the driver of the rise since 1980. Their "
    "critics say comparing yearly changes removes the long rise, so it can't show what caused it.\n"
    "It comes down to (on the record): Engelbeen, a skeptic, points out that the yearly changes in temperature have "
    "no long-term trend while CO2's yearly rise keeps growing, so temperature explains the wiggles, not the rise.",
  "f_beck":
    "They agree: chemists measured CO2 in the air long before modern stations, and some of those old readings "
    "around 1942 are high.\n"
    "They still disagree: Beck says they show the air everywhere went above 400 parts per million. Meijer and "
    "Keeling say they were taken near the ground, where local plants and soil swamp the reading.\n"
    "It comes down to (on the record): Engelbeen, a skeptic, also says most of the high readings came from places "
    "unfit for measuring the background air, and air trapped in Antarctic ice shows CO2 stalled in the 1940s.",
  "g_human":
    "They agree: the UN climate panel and well-known skeptics (Singer, Spencer, Eschenbach, Engelbeen, and the five "
    "authors of a 2025 report for the U.S. Energy Department) all say people caused the rise in CO2.\n"
    "They still disagree: Harde and Salby say that, once the other causes are ruled out, people's emissions are not "
    "what controls the CO2 level.\n"
    "It comes down to (on the record): skeptics who doubt much of climate science still say, in their own words, "
    "that people caused the rise. No peer-reviewed reply to Harde and Salby's 2021 paper was found.",
  "a_budget":
    "Not challenged: since 1958 the air has kept only about half of the CO2 people put out, so land and ocean take "
    "in more than they give off.\n"
    "It comes down to (on the record): two skeptic sources say the same. Engelbeen says this proves nature takes up "
    "the other half and is not the cause of the rise; the Energy Department's 2025 skeptic team says land and ocean "
    "absorb about half. No published challenge was found.",
  "a_iso":
    "Not challenged: burning fossil fuels dilutes the carbon-13 and carbon-14 in the air, and both have been "
    "falling.\n"
    "They still disagree: Berry reads the fading bomb carbon-14 as proof that CO2 leaves the air in about 16 years. "
    "Andrews says the ratio fell because fossil CO2 diluted it, while the amount of carbon-14 has not gone back "
    "down.\n"
    "It comes down to (on the record): skeptics agree. Singer wrote that the isotope evidence rules out the ocean as "
    "the source, and Engelbeen that burning fossil fuels has diluted the carbon-14. No peer-reviewed reply from "
    "Berry to Andrews was found.",
  "a_oxy":
    "Not challenged: oxygen in the air is falling, because burning uses it up, which shows the extra CO2 comes "
    "from burning.\n"
    "It comes down to (on the record): Engelbeen, a skeptic, says the oxygen records show the ocean and plants both "
    "take up CO2, which leaves fossil fuel burning as the only fast source. No published challenge was found.",
  "a_ocean":
    "Not challenged: the surface ocean has taken in about a quarter of the CO2 people put out, and it is turning "
    "more acidic.\n"
    "It comes down to (on the record): two skeptic sources say the same. Engelbeen says the carbon in the surface "
    "ocean keeps rising, so the extra CO2 goes in, not out; the Energy Department's 2025 skeptic team says the "
    "oceans took in more CO2, lowering their pH. No published challenge was found.",
  "a_ice":
    "They agree: ice holds bubbles of old air, and scientists measure the CO2 in them.\n"
    "They still disagree: Jaworowski says gases shift in the ice, so the bubbles can't show the past air. "
    "Etheridge's team measured that shifting directly, and their ice record lines up with up to 20 years of direct "
    "measurements of the air.\n"
    "It comes down to (on the record): Engelbeen, a skeptic, went through Jaworowski's objections and found too many "
    "out of date, physically impossible, or built on mistaken ages. No reply from Jaworowski was found.",
  "j_editors":
    "They agree: the journal kept the paper, and found nothing unethical in how it was published.\n"
    "They still disagree: Köhler's group wanted it withdrawn, and three board members say the outside experts found "
    "it no real alternative view. Harde says his reply was turned down without a chance to answer the reviewers.\n"
    "It comes down to (a values question): whether a journal should keep a paper its own experts call badly "
    "flawed, so the argument can go on in the open, or take it down.",
}
SUBDEBATES = [n[0] for n in N if n[5] == "SUBDEBATE"]
assert sorted(CONCLUSION) == sorted(SUBDEBATES), set(SUBDEBATES) ^ set(CONCLUSION)
for _k, _t in CONCLUSION.items():
    check_conclusion(_k, _t)

# ---- Checks ----------------------------------------------------------------------------------------
VALID = {"SUBDEBATE", "EVIDENTIAL", "AUTHORITY", "DEFINITIONAL", "NORMATIVE", "INFERENTIAL", "AGREES"}
keys = [n[0] for n in N]
assert len(keys) == len(set(keys)), "duplicate keys"
excerpts = [n[7] for n in N]
assert len(excerpts) == len(set(excerpts)), "two claims quote the same words"
for i, n in enumerate(N[1:], 1):
    assert n[5] in VALID, (n[0], n[5])
    assert (n[5] == "SUBDEBATE") == (n[2] == "root"), ("subdebates hang from the topic, and only they", n[0])
    assert n[2] in keys[:i], ("parent first", n[0])
    assert n[3] in CAMP, ("voice without a camp", n[3])
    assert "_" not in n[8] and "_" not in n[4], ("a key in reader-facing text", n[0])

# ---- Emit --------------------------------------------------------------------------------------------
def esc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")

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
lines.append('name: "Co2OriginCase"\n')
lines.append(f"# {root[4]}")
lines.append("# Generated by generators/gen_co2_origin.py; edit the data there.\n")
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
    if key in CONCLUSION:
        step(("event_type", "SET_CONCLUSION"), ("claim_id", next_id), ("conclusion", CONCLUSION[key]))
    next_id += 1
lines.append("steps {")
lines.append(f'  expectations {{ check_type: "COLLECTION_SIZE" expected_count: {next_id - 1} }}')
lines.append("}")
io.open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")

# How each thread ends: who has the last word on every line.
parents = {n[0]: n[2] for n in N[1:]}
by_key = {n[0]: n for n in N}
print(f"wrote {OUT}: {next_id - 1} claims, {sum(1 for n in N if n[5] == 'SUBDEBATE')} subdebates")
for leaf in [k for k in parents if k not in parents.values()]:
    n = by_key[leaf]
    print(f"  ends with {n[3]} ({CAMP[n[3]]}): {n[4][:80]}")
