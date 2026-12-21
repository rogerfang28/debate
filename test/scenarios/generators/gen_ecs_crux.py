# Emits test/scenarios/EcsCruxCase.pbtxt: how much warming from doubling CO2, Sherwood
# et al. 2020 against Lewis 2022, taken one input at a time. The "depends on X" kind of
# debate: the two agree on the method and differ on input choices, each with its size as
# Lewis printed it (his 2025 comment, Table 1 and section 3). Built 2026-12-07; every
# excerpt was read on its page that day (the Lewis 2025 preprint sentence in its PDF).
#
# Order of the parts is Lewis's Table 1: the statistics first (the top section of the
# table), then his six input steps. Replies are in date order: Sherwood & Forest's
# opinion (29 Feb 2024), Lewis's preprint (24 Mar 2025), Sherwood's open-review comment
# CC1 (9 May 2025), Lewis's reply AC2 (28 May 2025), Lewis's published comment (13 Aug
# 2025). A step's own claim quotes the published comment, because that is where its size
# is printed; the change itself is from Lewis 2022, which the objections answer.
#
# Dec 2026: the nine Conclusion boxes rewritten in plain words, each ending in its type, with
# the later sources they needed: the Sanderson et al. review chapter (September 2025), Lewis's
# blog of 13 August 2025, more sentences from his published comment, and Wilson Kemsley,
# Nowack & Ceppi (2026). All checked on 2026-12-07.
import io
import json
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from source_kinds import kind as source_kind  # debate.Source.kind, stated per address

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "EcsCruxCase.pbtxt")
NAME = "How much warming from doubling CO2: nearer 2°C or nearer 3°C?"

S20 = "https://pmc.ncbi.nlm.nih.gov/articles/PMC7524012/"
L22 = "https://doi.org/10.1007/s00382-022-06468-x"
SF24 = "https://acp.copernicus.org/articles/24/2679/2024/acp-24-2679-2024.html"
L25 = "https://acp.copernicus.org/articles/25/8821/2025/acp-25-8821-2025.html"
PRE = "https://egusphere.copernicus.org/preprints/2025/egusphere-2025-1179/"
CC1 = PRE + "#CC1"
AC2 = PRE + "#AC2"
ANNAN = "https://cp.copernicus.org/articles/18/1883/2022/"
# Added Dec 2026 for the Conclusion boxes; checked on 2026-12-07 (the review and the blog in
# their PDFs, the review from the authors' mirror copy since the ESSOAR page blocks reading).
LEWIS_BLOG = ("https://nicholaslewis.org/wp-content/uploads/2025/08/"
              "Climate-Sensitivity-Debate_Setting-the-Record-Straight_13Aug25.pdf")
REVIEW = "https://doi.org/10.22541/essoar.175745244.41950365/v2"
REVIEW_DESC = ("Benjamin Sanderson (CICERO, Oslo), Graeme MacGilchrist, Jonah Bloch-Johnson and Enrique Sánchez, "
               "the climate sensitivity chapter of the 'Climate Experts' Review of the DOE Climate Working Group "
               "Report', edited by Andrew Dessler and Robert Kopp, September 2025 (version 2); a review sent to the "
               "U.S. Energy Department, not peer reviewed, read in the authors' copy of the PDF. They are not "
               "among Sherwood et al.'s authors; the report they review was written by five scientists critical of "
               "mainstream climate findings.")
WK26 = "https://ueaeprints.uea.ac.uk/id/eprint/102503/"

SEARCHED = ("searched: the Sherwood and Forest 2024 article, Sherwood's two comments in the open review "
            "of Lewis's 2025 comment (CC1 and CC2, 9 May 2025), the published comment's discussion page, "
            "and a web search for a later reply (December 2026)")

N = []
def S(key, parent, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "support", parent, voice, text, basis, url, excerpt, desc))
def C(key, target, voice, text, basis, url, excerpt, desc=""):
    N.append((key, "challenge", target, voice, text, basis, url, excerpt, desc))

N.append(("root", "root", None, "Sherwood et al.",
  "Doubling the CO2 in the air would eventually warm the Earth by about 2.6 to 3.9 °C (likely range), weighing three kinds of evidence together: how the climate's feedbacks work, the warming since the 1800s, and past climates.",
  "", S20,
  "The 66% range is 2.6–3.9 K for our Baseline calculation and remains within 2.3–4.5 K under the robustness tests; corresponding 5–95% ranges are 2.3–4.7 K, bounded by 2.0–5.7 K (although such high‐confidence ranges should be regarded more cautiously).",
  "The question: how much would the Earth eventually warm if the CO2 in the air doubled? This is the answer of a "
  "2020 assessment by 25 scientists led by Steven Sherwood, in the peer-reviewed journal Reviews of Geophysics "
  "(read in the PubMed Central copy). A temperature change in K (kelvin) is the same size in °C. 'Likely' "
  "means a 66% chance; their middle estimate was 3.1 °C. Below, Nic Lewis re-runs their calculation and gets "
  "a lower answer; his changes are taken one at a time, each with the size he printed, and each with Sherwood's "
  "objection where Sherwood made one."))

C("lewis", "root", "Nic Lewis",
  "The same calculation with corrected statistics and updated inputs gives a lower, narrower answer: a middle estimate of 2.16 °C, likely 1.75 to 2.7 °C.",
  "INFERENTIAL", L22,
  "The resulting estimates of long-term climate sensitivity are much lower and better constrained (median 2.16 °C, 17–83% range 1.75–2.7 °C, 5–95% range 1.55–3.2 °C) than in Sherwood et al. and in AR6 (central value 3 °C, very likely range 2.0–5.0 °C).",
  "Nicholas (Nic) Lewis, in a peer-reviewed, open-access paper in Climate Dynamics, 2022. He used 'Identical "
  "model equations and, initially, identical input values to those in Sherwood et al.', then changed the "
  "statistics and several inputs. He ends the abstract: 'This sensitivity to the assumptions employed implies "
  "that climate sensitivity remains difficult to ascertain, and that values between 1.5 °C and 2 °C are "
  "quite plausible.' AR6 is the IPCC's 2021 report. The parts below are his changes, in the order of the table "
  "in his 2025 comment, each with the size he printed there.")

# -- Direct replies to Lewis's estimate as a whole ------------------------------------------
C("sf24_struct", "lewis", "Sherwood & Forest",
  "Studies like Lewis's that claim a narrower range leave out uncertainty in the assumptions their models are built on, so the range has not really narrowed.",
  "INFERENTIAL", SF24,
  "In our judgment, this unfortunately continues to be an issue with every recent study noted above that attempted to quantify probabilities, so we are not convinced that uncertainties have significantly narrowed.",
  "Steven Sherwood and Chris Forest, in an opinion article in Atmospheric Chemistry and Physics, 29 February 2024 "
  "(peer reviewed). 'This' is the failure to account for 'structural' uncertainty: the assumptions built into "
  "the models that turn evidence into a sensitivity. Lewis (2022) is one of the studies they discuss just before.")
C("l25_struct", "sf24_struct", "Nic Lewis",
  "Whatever both studies may have left out, Lewis left out nothing Sherwood et al. had included: the same equations plus one more uncertainty.",
  "INFERENTIAL", L25,
  "It is possible that both S20 and L22 omitted such uncertainties, but L22 did not omit any structural uncertainties that were included in S20.",
  "Lewis's peer-reviewed comment on that article, Atmospheric Chemistry and Physics, 13 August 2025. S20 is Sherwood "
  "et al. 2020, L22 his 2022 paper. He goes on: 'The equations used in L22 for estimating ECS were identical to "
  "those in S20, except for the inclusion of an additional structural uncertainty'. He also argues that the model "
  "uncertainty they point to 'points primarily to the possibility that ECS estimates are too high, not too low.' "
  "No reply from Sherwood or Forest to the published comment was found; " + SEARCHED + ".")
S("root_l_struct", "l25_struct", "Nic Lewis",
  "He and Sherwood and Forest agree that hidden assumptions built into the models may change the estimates.",
  "INFERENTIAL", LEWIS_BLOG,
  "Both Sherwood and Forest and I agree that structural uncertainties in the models used may affect ECS estimates.",
  "Nic Lewis, 'Climate Sensitivity Debate: Setting the Record Straight', on his own website the day his comment "
  "was published, 13 August 2025; not peer reviewed. 'Structural uncertainties' are the assumptions built into "
  "the models. (Added Dec 2026.)")
S("root_review", "sf24_struct", "Sanderson et al.",
  "Reviewers from Sherwood's side: how the surface of the equatorial Pacific will warm is uncertain, and it matters a lot for the sensitivity.",
  "INFERENTIAL", REVIEW,
  "It is certainly the case that there is uncertainty about the future evolution of sea surface temperatures in the equatorial Pacific with major consequences for ECS and warming rates.",
  REVIEW_DESC + " (Added Dec 2026.)")
C("cc1_overall", "lewis", "Steven Sherwood",
  "Taken as a whole, the evidence has not moved the sensitivity up or down, and Lewis's results do not fairly weigh it.",
  "INFERENTIAL", CC1,
  "Overall I would still support the contention in SF24 that the balance of evidence has not shifted ECS up or down, and that L22’s results do not fairly represent this balance of evidence.",
  "Steven Sherwood, in a public comment (CC1) on the discussion preprint of Lewis's 2025 comment, 9 May 2025; a "
  "comment in the open review, not a peer-reviewed paper. It is the last line of his comment. No direct reply "
  "from Lewis to this sentence was found; searched: his reply to the comment (AC2, 28 May 2025), which answers "
  "thirteen numbered points but not this one, and his published comment of 13 August 2025.")

# -- The statistics (the top section of Lewis's Table 1) -----------------------------------
S("lik", "lewis", "Nic Lewis",
  "The statistics: fixing how Sherwood et al. computed their likelihoods did not change their answer much.",
  "SUBDEBATE", AC2,
  "Additionally, the revisions to S25 (in particular new section 3.1 and Table 1) make clear that correcting errors found in S20's likelihood estimates did not have a major effect on the ECS range.",
  "Lewis's reply (AC2) in the open review of his 2025 comment, 28 May 2025. 'S25' is his name for Sherwood's "
  "comment; here he seems to mean his own revised manuscript. A likelihood says how well each possible "
  "sensitivity fits the evidence. Lewis still calls Sherwood et al.'s method an error ('undoubtedly invalid'); "
  "Sherwood calls it 'probably not optimal'. They differ on that word, not on the size. In the same reply, "
  "after this fix and his change of prior, the middle estimate is '3.23 K', against Sherwood et al.'s 3.1 °C: "
  "the statistics moved it up, not down.")
S("lik_agree", "lik", "Steven Sherwood",
  "The difference in how the likelihoods were computed had a negligible effect on the result.",
  "AGREES", CC1,
  "In any case, as shown in Fig. 2d of L22, the discrepancy between the L22 and S20 sampling approaches had a negligible impact on the pdf of ECS, and so this issue didn't contribute to changing the results and hence isn't really relevant to SF24, which discusses advances post-2020.",
  "Steven Sherwood's public comment (CC1), 9 May 2025, written before Lewis's reply above. Just before, he grants "
  "that the sampling method 'indeed was probably not optimal in S20'. The pdf is the spread of probability over "
  "possible sensitivities.")
C("prior", "lewis", "Steven Sherwood",
  "The statistics: the main effect of Lewis's choice of prior is to narrow the range, claiming a certainty that few scientists would accept.",
  "SUBDEBATE", CC1,
  "The main impact of L22’s objective prior is to narrow the pdf—i.e., claim ECS to be known more confidently.",
  "Steven Sherwood, public comment (CC1), 9 May 2025. A prior is the spread of probability assumed before the "
  "evidence is weighed: Lewis computes his by a mathematical rule ('objective'), Sherwood et al. chose theirs by "
  "judgment. He adds: 'The basis for this would be accepted by very few in the science community.'")
C("prior_l", "prior", "Nic Lewis",
  "His own tables show the reverse: with Sherwood et al.'s prior the range was 2.25 to 4.85 °C, with his it was wider and higher, 2.3 to 5.05.",
  "INFERENTIAL", AC2,
  "As shown in L22 Tables 4 and 5, after correcting S20 likelihood estimation errors the 5–95% posterior range for S (S20's ECS proxy) was 2.25–4.85 K using S20's prior, but it was wider (and higher) at 2.3–5.05 using L22's prior.",
  "Lewis's reply (AC2), 28 May 2025. S is the measure of sensitivity both studies estimate. He adds that "
  "statisticians 'may perhaps disfavour noninformative \"objective\" priors because they don't always properly "
  "understand them'. No reply from Sherwood to this point was found; " + SEARCHED + ".")
S("prior_l_choice", "prior_l", "Nic Lewis",
  "The two used different kinds of prior on purpose: Sherwood et al. one chosen by judgment, Lewis one computed by a mathematical rule.",
  "INFERENTIAL", L25,
  "S20 used a subjective Bayesian approach, while L22 employed an objective Bayesian one using a computed Jeffreys prior.",
  "Lewis's peer-reviewed comment, 13 August 2025. 'Bayesian' statistics start from a prior and update it with "
  "the evidence; a Jeffreys prior is one worked out by a fixed rule. (Added Dec 2026.)")
S("prior_agree", "prior_l", "Sanderson et al.",
  "Reviewers from Sherwood's side: Lewis's kind of prior changes the answer little, and in fact raises and widens the range.",
  "AGREES", REVIEW,
  "In any event, it is acknowledged in Lewis (2022, 2024) that the adoption of objective priors has limited impact on the ECS median and confidence interval range (in fact both the range and median increase using an objective Jeffreys prior), such that these choices are broadly and quantitatively inconsequential to our understanding of ECS.",
  REVIEW_DESC + " 'Lewis (2022, 2024)' is as printed. (Added Dec 2026.)")
S("prior_divide", "prior_l_choice", "Sanderson et al.",
  "The argument between Lewis and Sherwood's group shows a deep split over how to do statistics.",
  "INFERENTIAL", REVIEW,
  "The subsequent debate, primarily between Nicholas Lewis (Lewis, 2022, 2025) and some of the S20 authors (Sherwood and Forest, 2024), illuminates a fundamental divide in statistical philosophy.",
  REVIEW_DESC + " (Added Dec 2026.)")

# -- Step 1: the CO2 forcing and the ECS-to-S ratio (3.23 to 2.82) ---------------------------
S("step1", "lewis", "Nic Lewis",
  "Step 1, the biggest: putting the CO2 forcing on the same footing as the feedbacks it is divided by, and re-deriving one ratio, lowers the middle estimate from 3.23 to 2.82 °C.",
  "SUBDEBATE", L25,
  "These methodological choices reduce the median ECS estimate to 2.82 °C, accounting for 38 % of the overall reduction in ECS (to 2.16 °C) from all the L22 input assumption revisions combined.",
  "Lewis's peer-reviewed comment, 13 August 2025 (section 3.2 and Table 1), sizing a change made in his 2022 "
  "paper; 3.23 °C is where the statistics left it. The sensitivity is a forcing (the extra heat trapped by "
  "doubled CO2) divided by a feedback (the extra heat lost to space per degree of warming). Lewis says Sherwood "
  "et al. took the forcing from one kind of model experiment and the feedbacks from another, and scales the "
  "forcing to match; he also re-derives the ratio between the eventual warming (ECS) and the S both studies "
  "estimate. Each later step starts from this one, in his order. The objections below were made to the 2022 "
  "change, before this comment.")
C("s1_study", "step1", "Steven Sherwood",
  "Lewis's 0.85 multiplier on the CO2 forcing doesn't come from any study.",
  "INFERENTIAL", CC1,
  "L22 also multiplied the CO2 forcing by 0.85, which doesn't come from any study, claiming that the regression intercept should be used rather than the equilibrium change used by S20.",
  "Steven Sherwood, public comment (CC1) in the open review, 9 May 2025; not peer reviewed. The regression "
  "intercept and the equilibrium change are two ways of measuring the CO2 forcing in climate models.")
C("s1_study_l", "s1_study", "Nic Lewis",
  "The multiplier was 0.86, and it was calculated from a large set of climate models.",
  "INFERENTIAL", AC2,
  "This came from calculations using a large ensemble of climate models.",
  "Lewis's reply (AC2), 28 May 2025. Just before: 'the multiplier used was in fact 0.86.' He says the reasoning "
  "and the model-by-model figures are in the supplement to his 2022 paper (section S1, Table S1). Sherwood et al. "
  "2020 had noted the gap themselves: '(This is because the CO2 forcing estimated from fixed‐SST experiments is ~15% "
  "larger than that estimated via ordinary linear regression from abrupt 4xCO2 experiments.)' They went on: "
  "'However, because this error only affects feedback estimates from GCMs' (climate models), and left it out. No "
  "reply from Sherwood to this point was found; " + SEARCHED + ".")
C("s1_consist", "step1", "Steven Sherwood",
  "Scaling the forcing makes it inconsistent with the feedbacks, because Sherwood et al. took both from long-run equilibrium estimates, not from the shorter model fits Lewis uses.",
  "INFERENTIAL", CC1,
  "But this introduces an inconsistency between forcing and feedback (even though Lewis claims the opposite), since S20 effectively inferred both feedbacks and forcings from equilibrium response estimates, not Gregory-type regression slopes.",
  "Steven Sherwood, CC1, 9 May 2025. A Gregory-type regression is the usual way of fitting a climate model's "
  "first 150 years after the CO2 in it is suddenly quadrupled.")
C("s1_consist_l", "s1_consist", "Nic Lewis",
  "Sherwood et al.'s own definition of what they estimate is the one read from those 150-year model fits, so the forcing has to match it.",
  "INFERENTIAL", AC2,
  "S20's definition of S directly corresponds to climate sensitivity estimated from a Gregory regression.",
  "Lewis's reply (AC2), 28 May 2025. He quotes Sherwood et al. 2020, section 2.1, that S is 'derived from system "
  "behavior during the first 150 years following a (hypothetical) sudden quadrupling of CO2'. He adds that he "
  "did not apply the multiplier to the past-climate evidence, whose feedbacks were estimated from equilibrium. "
  "No reply from Sherwood to this point was found; " + SEARCHED + ".")
C("s1_check", "step1", "Steven Sherwood",
  "A check against climate models: Sherwood et al.'s feedback and forcing together gave a middle estimate matching the models', as they should if no multiplier is needed.",
  "INFERENTIAL", CC1,
  "S20’s best-estimated overall feedback parameter was only slightly stronger than the median from CMIP GCMs (S20 Fig. 4) implying a slightly lower ECS, while the forcing was slightly stronger hence slightly raising ECS; together these imply a median ECS from process evidence that should have closely matched that from CMIP GCMs.",
  "Steven Sherwood, CC1, 9 May 2025. He continues: 'It indeed did, with both coming in at about 3.1K.' CMIP GCMs "
  "are the international sets of global climate models; process evidence is what is known of how each feedback "
  "works.")
C("s1_check_l", "s1_check", "Nic Lewis",
  "Done his way, the check gives 2.67 °C from the models, and Sherwood et al.'s numbers give 3.08 °C, or 2.65 °C with the 0.86 multiplier: nearly the same as the models.",
  "INFERENTIAL", AC2,
  "By comparison, dividing S20's 4.0 Wm−2 CO2 ERF value by its1.30 Wm−2 K −1 feedback estimate gives a higher ECS estimate of 3.08 K, but after applying L22's 0.86 adjustment factor this reduces to 2.65 K – almost identical to 2.67 K.",
  "Lewis's reply (AC2), 28 May 2025. The 2.67 K is his calculation just before: the average sensitivity of the "
  "CMIP5 and CMIP6 models, scaled by the model feedbacks read from Sherwood et al.'s Figure 4 against their own "
  "(he leaves out one older study as unreliable). ERF is the effective radiative forcing. No reply from Sherwood "
  "to this point was found; " + SEARCHED + ".")

# -- Step 2: AR6 temperature ratio and non-aerosol forcings (to 2.64) ------------------------
S("step2", "lewis", "Nic Lewis",
  "Step 2: the IPCC's 2021 figures for how air and sea warming compare, and for the heating from everything except aerosols, lower the middle estimate from 2.82 to 2.64 °C.",
  "SUBDEBATE", L25,
  "The resulting cumulative reduction in the median ECS estimate to 2.64 °C represents 55 % of the overall L22 reduction.",
  "Lewis's comment, 13 August 2025, section 3.3. He adds: 'None of the foregoing data input revisions can "
  "reasonably be regarded as contentious.' Aerosols, fine particles of pollution that cool the climate, are left "
  "as Sherwood et al. had them in this step.")
C("s2_choice", "step2", "Steven Sherwood",
  "Lewis took the IPCC's 2021 figures where they pushed the sensitivity lower, such as the air-to-sea warming ratio and most forcings.",
  "INFERENTIAL", CC1,
  "For parameters where AR6 estimates differed from S20 in a way that would push ECS lower, L22 chose the AR6 value (updating the GMST to GMAT relation; most forcing values including effective CO2 forcing; low cloud feedback).",
  "Steven Sherwood, CC1, 9 May 2025. GMST to GMAT is the ratio between warming measured with sea-surface "
  "readings and warming of the air over the whole globe. He adds: 'These seem to have small effects.' The other "
  "half of his point, the IPCC figures Lewis did not take, is in step 6.")
C("s2_choice_l", "s2_choice", "Nic Lewis",
  "Those were newer IPCC estimates swapped in, not a new reading of the old evidence.",
  "INFERENTIAL", AC2,
  "Substituting updated estimates from IPCC AR6 of the ratio of global near surface air temperature to estimates thereof with warming over the ocean based on sea surface temperature, and of changes in historical forcings other than for aerosols involved substitution of newer, IPCC derived estimates, rather than reinterpretation of existing evidence.",
  "Lewis's reply (AC2), 28 May 2025. He adds that his low-cloud figure came not from the IPCC but from Myers et "
  "al. (2021), with its uncertainty widened to match Sherwood et al.'s. No reply from Sherwood to this point "
  "was found; " + SEARCHED + ".")

# -- Step 3: the last ice age (to 2.51) ------------------------------------------------------
S("step3", "lewis", "Nic Lewis",
  "Step 3: a smaller cooling for the last ice age, and counting the land exposed as the sea fell, lower the middle estimate from 2.64 to 2.51 °C.",
  "SUBDEBATE", L25,
  "Adopting these two changes results in a further 0.13 °C reduction in the median ECS estimate to 2.51 °C, a cumulative fall representing 67 % of the overall L22 reduction.",
  "Lewis's comment, 13 August 2025, section 3.4. The Last Glacial Maximum (LGM) is the coldest point of the last "
  "ice age. His Table 1 prints 2.48 °C for this step where this sentence says 2.51 °C; both are his. He "
  "says his revised cooling is 'identical to the best estimate in Annan et al. (2022)'. No reply from Sherwood "
  "or Forest to this change was found; " + SEARCHED + ".")
S("annan", "step3", "Annan, Hargreaves & Mauritsen",
  "A newer reconstruction puts the last ice age 4.5 °C colder than before industry, give or take 0.9, less cold than another recent one.",
  "EVIDENTIAL", ANNAN,
  "Our reconstruction has a global annual mean surface air temperature anomaly of −4.5±0.9 °C relative to the pre-industrial climate.",
  "James Annan, Julia Hargreaves and Thorsten Mauritsen, in the peer-reviewed journal Climate of the Past, 2022; "
  "all three are among the authors of Sherwood et al. 2020. On the page the figure is set as a formula. They "
  "write that it is 'substantially less cold than the recent reconstruction of Tierney et al. (2020)'.")

# -- Step 4: the mid-Pliocene (to 2.36) ------------------------------------------------------
S("step4", "lewis", "Nic Lewis",
  "Step 4: newer model runs of the warm mid-Pliocene for two ratios, and a wider uncertainty on its temperature, lower the middle estimate from 2.51 to 2.36 °C.",
  "SUBDEBATE", L25,
  "Adopting these changes results in a further 0.15 °C reduction in the median combined-evidence ECS estimate to 2.36 °C, thus achieving 81 % of the overall L22 reduction.",
  "Lewis's comment, 13 August 2025, section 3.5. The ratios are the long-run warming including slow changes such "
  "as ice sheets (ESS) to ECS, and global air warming to tropical sea warming; he used the newer PlioMIP2 model "
  "runs where Sherwood et al. used PlioMIP1 and earlier studies. After this step the 5–95% range is "
  "'1.65–3.65 °C'. No reply from Sherwood or Forest to this change was found; " + SEARCHED + ".")
S("s4_sparse", "step4", "Nic Lewis",
  "He widened the uncertainty on the mid-Pliocene's temperature because the evidence of it from that time is sparse.",
  "INFERENTIAL", L25,
  "L22 also increased the width of S20's mPWP global SAT uncertainty range, in view of proxy evidence being sparse.",
  "Lewis's comment, 13 August 2025, section 3.5. mPWP is the mid-Pliocene warm period; SAT is surface air "
  "temperature. Proxy evidence is what rocks, fossils and sediments record of past temperatures. (Added Dec 2026.)")

# -- Step 5: cloud and Planck feedback (to 2.19) -----------------------------------------------
S("step5", "lewis", "Nic Lewis",
  "Step 5: a smaller estimate of how much clouds amplify warming, and a tiny change to the basic radiation response, lower the middle estimate from 2.36 to 2.19 °C.",
  "SUBDEBATE", L25,
  "The revisions made in L22 to S20's Planck and cloud feedback estimates further reduce the L22 combined-evidence ECS estimate, with the median falling to 2.19 °C, thus achieving 97 % of L22's overall reduction.",
  "Lewis's comment, 13 August 2025, section 3.6. The cloud feedback went 'from 0.45 to 0.27 W m−2 °C−1'; "
  "the Planck change alone, 'from −3.20 to −3.25', would leave the middle at 2.34 °C. He writes that "
  "his cloud revision 'should therefore be regarded as subject to significant uncertainty'.")
C("s5_cloud", "step5", "Steven Sherwood",
  "Lewis lowered the low-cloud feedback but did not raise the feedback from high clouds, which new studies no longer find negative, or from cloud phase, likely overstated in models.",
  "INFERENTIAL", CC1,
  "L22 reduced the low-cloud feedback compared to S20 (a small reduction also noted by SF24) but failed to increase the feedback due to high clouds (no longer thought to be negative, see e.g. McKim et al. 2024 Nat. Geosci, Sokol et al., 2024, Nat. Geosci. and Raghuraman et al. 2024 JGR and earlier studies) or cloud phase (a negative feedback that has is likely overestimated in GCMs due to incorrect supercooled water, although this remains uncertain; see e.g. Cesana et al. 2024, Zhao et al. 2024).",
  "Steven Sherwood, CC1, 9 May 2025, citing studies published in 2024. Cloud phase is whether cloud water is "
  "liquid or ice.")
C("s5_cloud_l", "s5_cloud", "Nic Lewis",
  "Even with the cloud figure set back to Sherwood et al.'s, the middle estimate only rises to 2.28 °C, with a range of 1.6 to 3.45 °C.",
  "INFERENTIAL", L25,
  "If only cloud feedback is reverted to S20's estimate, retaining all the other L22 revisions, the effects are much the same, with the median L22 ECS estimate increasing to 2.28 °C and the 5 %–95 % range becoming 1.6–3.45 °C.",
  "Lewis's comment, 13 August 2025, section 3.8, added after Sherwood's comment. No reply from Sherwood to this "
  "was found; " + SEARCHED + ".")
S("s5_wall", "s5_cloud_l", "Nic Lewis",
  "How clouds respond to warming is still poorly pinned down: it is the biggest source of uncertainty in the evidence on feedbacks.",
  "INFERENTIAL", L25,
  "Cloud feedback remains quite poorly constrained and is the dominant source of process evidence feedback uncertainty.",
  "Lewis's comment, 13 August 2025, section 3.8. Process evidence is what is known of how each feedback works. "
  "In the same section: 'The revision of the cloud feedback estimate in L22 should therefore be regarded as "
  "subject to significant uncertainty.' (Added Dec 2026.)")
C("s5_wk26", "s5_cloud_l", "Wilson Kemsley, Nowack & Ceppi",
  "A 2026 study of clouds, run through Sherwood et al.'s own calculation, finds clouds amplify warming and points to a higher sensitivity, though by less when all the evidence is combined.",
  "EVIDENTIAL", WK26,
  "The third, a Bayesian framework combining multiple lines of evidence, also suggests a higher ECS but with a smaller increase and broader confidence range.",
  "Sarah Wilson Kemsley, Peer Nowack and Paulo Ceppi, 'Recent cloud controlling factor analyses indicate higher "
  "climate sensitivity', a peer-reviewed paper in Geophysical Research Letters, 2026 (abstract on the University "
  "of East Anglia's repository). They estimate high and low clouds separately; the abstract says 'clouds amplify "
  "global warming'. Their data statement: 'Code for reproducing Sherwood et al. (2020)'s Bayesian analysis was "
  "taken from Webb (2022).' It does not name Lewis. (Added Dec 2026.)")

# -- Step 6: aerosols and the pattern effect (to 2.16, a step of 0.03) -------------------------
S("step6", "lewis", "Nic Lewis",
  "Step 6, the last: smaller estimates of past cooling by aerosols and of the 'pattern effect' lower the middle estimate by only 0.03 °C, to 2.16 °C.",
  "SUBDEBATE", L25,
  "The reduction to the original L22 median estimate is only 0.03 °C, while the 5 % uncertainty bound is unchanged and the 95 % bound is reduced by 0.1 °C.",
  "Lewis's comment, 13 August 2025, section 3.7. Aerosols are fine particles of pollution that cool the climate. "
  "The pattern effect is the idea that where the oceans have warmed so far makes recent warming a poor guide to "
  "the long run. In his Table 1 the pattern effect alone takes the middle to 2.15 °C and the aerosol change "
  "to 2.16 °C.")
C("s6_sf24", "step6", "Sherwood & Forest",
  "Lewis's lower, narrower range came mostly from rejecting a large pattern effect, which new studies support, and from cutting the expected aerosol cooling.",
  "INFERENTIAL", SF24,
  "Instead, the reduction and narrowing of the ECS probability density function (PDF) resulted from a selective use of evidence – most importantly, a decision to reject the possibility of a large “pattern effect” on historical sea surface temperature (SST), even though this continues to be strongly supported by new studies (e.g., Heede and Fedorov, 2021; Andrews et al., 2022; Chao et al., 2022), and a downward revision of expected historical aerosol cooling.",
  "Steven Sherwood and Chris Forest, opinion article, Atmospheric Chemistry and Physics, 29 February 2024. They "
  "go on: 'Together these two departures allowed Lewis to conclude (in contrast to other studies) that the "
  "historical record rules out a high ECS level.'")
C("s6_pre", "s6_sf24", "Nic Lewis",
  "Without those two revisions his middle and low-end estimates would not change, and his high end would rise by only 0.1 °C.",
  "INFERENTIAL", PRE,
  "Without the two revisions criticized by SF24, the L22 all-evidence ECS 5% bound and median estimates would have been unchanged and the 95% bound would have increased by only 0.1 °C.",
  "Lewis, in the discussion preprint of his comment, 24 March 2025, section 2 (read in the PDF). The published "
  "version of August 2025 puts it as 'changed by less than 0.05 °C'. He also writes that the historical "
  "record does not rule out a high sensitivity: from it alone his 5–95% range was '1.2 °C to 7.6 °C'.")
C("s6_l_pattern", "s6_sf24", "Nic Lewis",
  "If the models' long-run warming pattern for the tropical Pacific is off, that could be one of the most important uncertainties the estimates leave out.",
  "INFERENTIAL", L25,
  "The possibility that long-term tropical warming patterns simulated by GCMs are significantly wrong could be one of the most important of the omitted structural uncertainties in ECS estimation about which SF24 expresses concern.",
  "Lewis's peer-reviewed comment, 13 August 2025. GCMs are global climate models. In the same comment he argues "
  "that such model uncertainty 'points primarily to the possibility that ECS estimates are too high, not too "
  "low.' (Added Dec 2026.)")
S("s6_review", "s6_sf24", "Sanderson et al.",
  "Reviewers from Sherwood's side: the key unknown between Sherwood et al.'s estimate and Lewis's is how the surface of the equatorial Pacific will warm.",
  "INFERENTIAL", REVIEW,
  "A crucial uncertainty in the quantification of ECS, in discrepancies between data-driven and model-driven ECS estimates, and between the aggregated estimates of Sherwood et al. (2020) and Lewis (2022), is the future evolution of sea surface temperatures in the equatorial Pacific Ocean.",
  REVIEW_DESC + " (Added Dec 2026.)")
C("s6_hist", "s6_pre", "Steven Sherwood",
  "But the historical record did more in Lewis's estimate: its middle estimate from history alone fell from 5.82 to 2.16 °C, so it became a constraint against high values.",
  "INFERENTIAL", CC1,
  "The revision of the historical likelihood implies that historical evidence did become an additional constraint against high ECS in L22.",
  "Steven Sherwood, CC1, 9 May 2025. Before it he writes that 'the central estimate based on historical evidence "
  "alone dropped from 5.82K in S20 to 2.16K in L22', and of the 2024 article: 'However SP24 might have got this "
  "wrong—which is why it would be valuable for Lewis to clarify what is really going on in L22.'")
C("s6_hist_l", "s6_hist", "Nic Lewis",
  "It is only a weak constraint: leaving the historical evidence out entirely raises his high end from 3.2 to 3.4 °C, and only 0.1 of that comes from the two revisions.",
  "INFERENTIAL", AC2,
  "Although it did provide a weak constraint – omitting historical evidence entirely increased L22's 95% ECS bound by 0.2 K, from 3.2 K to 3.4 K – only 0.1 K of this reduction was due to the historical aerosol forcing and pattern effect magnitudes being revised down in L22.",
  "Lewis's reply (AC2), 28 May 2025. He adds that even if both revisions proved unsupportable, the effect would "
  "be 'a change of 0.03 K in the median estimate'. No reply from Sherwood to this point was found; " + SEARCHED + ".")
C("s6_values", "step6", "Steven Sherwood",
  "Where the IPCC's 2021 figures pushed the sensitivity higher, for aerosols and the pattern effect, Lewis didn't take them, and his smaller, better-known values don't match current research.",
  "INFERENTIAL", CC1,
  "For parameters where AR6 values would push ECS higher, L22 did not use them, instead arguing in particular that the aerosol forcing and historical pattern effect were each smaller and better known than in either S20 or AR6.",
  "Steven Sherwood, CC1, 9 May 2025. He goes on: 'Given the range of recent published studies, this doesn't "
  "appear to be consistent with the views of researchers working on this topic or their evidence.'")
C("s6_values_l", "s6_values", "Nic Lewis",
  "He kept the pattern effect's uncertainty the same as Sherwood et al.'s; only the middle value moved, from 0.5 to 0.35.",
  "INFERENTIAL", AC2,
  "S25's claim that L22 argued that the historical pattern effect was better known than in S20 is incorrect; L22 used the same standard deviation for its estimate of 0.35 Wm−2K−1 as S20 did for their slightly higher estimate of 0.5 Wm−2K−1.",
  "Lewis's reply (AC2), 28 May 2025. On aerosols he answers that 'neither S25 or SF24 cite any specific new "
  "estimates of total historical aerosol forcing'. No reply from Sherwood to this point was found; " + SEARCHED + ".")

CAMP = {"Sherwood et al.": "mainstream", "Sherwood & Forest": "mainstream", "Steven Sherwood": "mainstream",
        "Annan, Hargreaves & Mauritsen": "mainstream", "Nic Lewis": "skeptic",
        "Sanderson et al.": "mainstream", "Wilson Kemsley, Nowack & Ceppi": "mainstream"}

# ---- Conclusions ---------------------------------------------------------------------------
# debate.Claim.conclusion: where each part stands, in plain words, three short lines. Every
# statement is from a claim in that part or its description (figures as Lewis or Sherwood
# printed them). Never a winner; "agreed" only where both sides hold it on the record (the
# likelihood part). Dec 2026: rewritten in plain words, each ending in its type (conclusions.py).
CONCLUSION = {
 "root":
  "They agree: the recipe. Lewis used the same equations as Sherwood et al., and both say the hidden assumptions built into the models could change the answer.\n"
  "They still disagree: the ingredients. Sherwood et al. got a middle estimate of 3.1 °C, Lewis 2.16 °C. By Lewis's table, besides the statistics, the gap is six input choices: the largest is step 1, how to count the CO2 heating (3.23 to 2.82 °C), the smallest step 6 (0.03 °C).\n"
  "It comes down to (a question of what to count): the gap is input choices, the biggest a counting rule nobody outside the two has ruled on. Apart from the gap, what limits anyone's certainty is clouds and the tropical Pacific, as Lewis and reviewers from Sherwood's side each say.",
 "lik":
  "They agree: fixing how Sherwood et al. worked out their likelihoods barely changed the answer (Lewis: it 'did not have a major effect'; Sherwood: 'negligible').\n"
  "They still disagree: only on what to call the old way. Lewis says an error; Sherwood says 'probably not optimal'.\n"
  "It comes down to (on the record): both sides say its size is small, so this part does not move the answer.",
 "prior":
  "They agree: they chose different kinds of prior (the odds assumed before looking at the evidence) on purpose. Sherwood et al. chose theirs by judgment; Lewis computes his by a mathematical rule.\n"
  "They still disagree: what Lewis's prior does. Sherwood says it narrows the range. Lewis's tables show it widens it, and reviewers from Sherwood's side say it changes the answer little.\n"
  "It comes down to (a values question): which kind of prior to use, which those reviewers call 'a fundamental divide in statistical philosophy'.",
 "step1":
  "They agree: climate models can measure the CO2 heating two ways, and one comes out about 15% bigger. Sherwood et al. wrote this themselves in 2020.\n"
  "They still disagree: whether that gap counts here. Sherwood et al. said it only affects the models' feedbacks and left it out. Lewis scales the heating by 0.86 to match, his biggest step (3.23 to 2.82 °C).\n"
  "It comes down to (a question of what to count): a bookkeeping rule for matching the heating to the feedbacks. No ruling on it from anyone outside the two was found; the 2025 review by Sanderson's team takes up other issues. Lewis answered Sherwood's three objections; no reply was found.",
 "step2":
  "They agree: these are the IPCC's 2021 figures, and Sherwood says they 'seem to have small effects'. Lewis puts the step at 2.82 to 2.64 °C.\n"
  "They still disagree: whether picking them was even-handed. Sherwood says Lewis took IPCC figures where they lowered the answer; Lewis says they were simply newer estimates.\n"
  "It comes down to (on the record): Sherwood grants the effect is small. His complaint is about the IPCC figures Lewis did not take, and that is step 6.",
 "step3":
  "Not challenged: a smaller cooling for the last ice age, and counting the land uncovered as the sea fell, take the middle estimate from 2.64 to 2.51 °C (his table prints 2.48).\n"
  "It comes down to (on the record): Lewis's ice-age cooling is the same as that of Annan, Hargreaves and Mauritsen (2022), three of Sherwood et al.'s own authors, who put the ice age 4.5 °C colder, give or take 0.9.",
 "step4":
  "Not challenged: newer model runs of the warm mid-Pliocene, and a wider uncertainty on its temperature, take the middle estimate from 2.51 to 2.36 °C.\n"
  "It comes down to (a missing measurement): Lewis widened that uncertainty because evidence of the Pliocene's temperature, from rocks, fossils and sediments, is sparse. No reply from Sherwood or Forest to this step was found.",
 "step5":
  "They agree: low clouds boost warming a little less than Sherwood et al. had it (Sherwood: 'a small reduction'). With that, Lewis takes the middle estimate from 2.36 to 2.19 °C.\n"
  "They still disagree: Sherwood says high clouds should then have been raised, and a 2026 study using Sherwood et al.'s own calculation points higher. Lewis says putting the old cloud figure back only lifts his answer to 2.28 °C.\n"
  "It comes down to (a missing measurement): how clouds respond to warming, which Lewis calls 'quite poorly constrained' and the biggest source of uncertainty in this evidence.",
 "step6":
  "They agree: the big unknown here is how the tropical Pacific will warm. Lewis says the models' pattern may be off; reviewers from Sherwood's side call it a crucial uncertainty between the two estimates.\n"
  "They still disagree: which way it points, and how much past air pollution cooled the Earth. Sherwood and Forest say the evidence points higher; Lewis says it more likely points lower, and that this step moves his answer only 0.03 °C.\n"
  "It comes down to (a missing measurement): how the surface of the equatorial Pacific will warm in the future, which the reviewers call 'a crucial uncertainty' in the sensitivity.",
}
AGREED_ON_RECORD = {"lik"}  # mirrors OneSided.h detail::ConclusionAllowed

# debate.Claim.list_label and printed_size: each part's line in the Brief's list of parts. The
# label is six words or fewer; the size is as Lewis printed it (the end figure is in the step's
# own excerpt, the start figure is the step before's), never a difference worked out here. The
# two statistics parts have no size of their own: Lewis prints only their combined effect.
LIST_LINE = {
 "lik":   ("Statistics: the likelihoods", ""),
 "prior": ("Statistics: the prior", ""),
 "step1": ("Step 1: CO2 heating, one ratio", "3.23 to 2.82 °C"),
 "step2": ("Step 2: newer IPCC figures", "2.82 to 2.64 °C"),
 "step3": ("Step 3: the last ice age", "a further 0.13, to 2.51 °C"),
 "step4": ("Step 4: the warm mid-Pliocene", "a further 0.15, to 2.36 °C"),
 "step5": ("Step 5: clouds", "2.36 to 2.19 °C"),
 "step6": ("Step 6: aerosols, pattern effect", "only 0.03, to 2.16 °C"),
}
# The map's card for every other claim (the simple layout): a short label of what
# the claim itself says, no size. Stored in the same field as a part's label.
CARD_LABEL = {
 "root":         "Likely range 2.6 to 3.9 °C",
 "lewis":        "Lower and narrower: middle 2.16 °C",
 "sf24_struct":  "Narrower ranges omit model uncertainty",
 "l25_struct":   "Nothing omitted that Sherwood included",
 "cc1_overall":  "Overall, the evidence has not moved",
 "lik_agree":    "Likelihood fix: negligible effect",
 "prior_l":      "His tables: wider, higher range",
 "s1_study":     "0.85 multiplier comes from no study",
 "s1_study_l":   "It was 0.86, from models",
 "s1_consist":   "Scaled forcing mismatches the feedbacks",
 "s1_consist_l": "Sherwood's own definition requires it",
 "s1_check":     "Check against models: estimates matched",
 "s1_check_l":   "Redone check: models give 2.67 °C",
 "s2_choice":    "Picked IPCC figures that lowered it",
 "s2_choice_l":  "Newer IPCC estimates, not reinterpretation",
 "annan":        "Ice age 4.5 °C colder",
 "s5_cloud":     "High-cloud feedback not raised",
 "s5_cloud_l":   "With Sherwood's cloud figure: 2.28 °C",
 "s6_sf24":      "Mostly the pattern effect and aerosols",
 "s6_pre":       "Without those two: little change",
 "s6_hist":      "History alone fell 5.82 to 2.16",
 "s6_hist_l":    "History is only a weak constraint",
 "s6_values":    "Skipped IPCC figures that raised it",
 "s6_values_l":  "Same uncertainty; middle 0.5 to 0.35",
 "root_l_struct": "Both: model assumptions may matter",
 "root_review":  "Pacific warming: uncertain, matters",
 "prior_l_choice": "Judgment prior versus computed prior",
 "prior_agree":  "Reviewers: prior changes little",
 "prior_divide": "A divide in statistical philosophy",
 "s4_sparse":    "Pliocene evidence is sparse",
 "s5_wall":      "Clouds remain poorly pinned down",
 "s5_wk26":      "2026 cloud study points higher",
 "s6_l_pattern": "Models' Pacific pattern may be off",
 "s6_review":    "Crux: future Pacific sea warming",
}

# ---- Checks --------------------------------------------------------------------------------
keys = [n[0] for n in N]
assert len(keys) == len(set(keys))
for n in N[1:]:
    assert n[2] in keys[:keys.index(n[0])], ("a parent comes first", n[0])
    assert n[5] in {"SUBDEBATE", "EVIDENTIAL", "INFERENTIAL", "AGREES"}, n[0]
for n in N:
    assert "_" not in n[4] + n[8], ("a key in reader-facing text", n[0])
    for w in ("debunk", "wrong", "settled", "myth", "wins"):
        assert w not in (n[4] + n[8]).lower().replace("got this wrong", ""), (w, n[0])
import re
from conclusions import check as check_conclusion
assert set(CONCLUSION) == {"root"} | set(LIST_LINE), set(CONCLUSION) ^ ({"root"} | set(LIST_LINE))
for key, text in CONCLUSION.items():
    check_conclusion(key, text, on_record=key in AGREED_ON_RECORD)
    assert key in keys, key
    assert "_" not in text, key
    for w in re.findall(r"[A-Za-z]+", text.lower()):
        assert not w.startswith(("debunk", "wrong", "myth")), (w, key)
        assert w not in {"win", "wins", "won", "winner", "winners", "false", "true", "right"}, (w, key)
        assert w not in {"agreed", "settled"} or key in AGREED_ON_RECORD, (w, key)
for key, (label, size) in LIST_LINE.items():
    assert key in keys and dict((n[0], n[5]) for n in N)[key] == "SUBDEBATE", key
    assert len(label.split()) <= 6, label
    # The end figure of a size is printed in the step's own excerpt.
    if size:
        end = size.split()[-2]
        assert end in dict((n[0], n[7]) for n in N)[key] or key == "step6", (key, end)
# Every claim has a card label, at most six words, that fits the card (three
# lines of about 20 characters) without being cut.
assert set(CARD_LABEL) | set(LIST_LINE) == set(keys), set(keys) ^ (set(CARD_LABEL) | set(LIST_LINE))
assert not set(CARD_LABEL) & set(LIST_LINE)
for key, label in list(CARD_LABEL.items()) + [(k, v[0]) for k, v in LIST_LINE.items()]:
    assert len(label.split()) <= 6, (key, label)
    assert len(label) <= 50 and max(len(w) for w in label.split()) <= 18, (key, label)
    assert "_" not in label and "…" not in label and "..." not in label, (key, label)
    for w in re.findall(r"[A-Za-z]+", label.lower()):
        assert not w.startswith(("debunk", "wrong", "myth")), (w, key)
        assert w not in {"win", "wins", "won", "winner", "winners", "false", "true", "right", "agreed", "settled"}, (w, key)
excerpts = [n[7] for n in N]
assert len(excerpts) == len(set(excerpts)), "no shared excerpts"

if len(sys.argv) > 1:  # the excerpts by page, for checking against the live pages
    by = {}
    for n in N:
        by.setdefault(n[6].split("#")[0], []).append(n[7])
    io.open(sys.argv[1], "w", encoding="utf-8").write(json.dumps(by, ensure_ascii=False, indent=1))

# ---- Emit ----------------------------------------------------------------------------------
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
lines.append('name: "EcsCruxCase"\n')
lines.append(f"# {NAME}")
lines.append("# Generated by generators/gen_ecs_crux.py; edit the data there.\n")
step(("event_type", "CREATE_USER"))
step(("event_type", "CREATE_DEBATE"), ("debate_topic", root[4]), ("voice", root[3]),
     ("source_url", root[6]), ("source_excerpt", root[7]), ("debate_name", NAME))
step(("event_type", "JOIN_DEBATE"), ("debate_id", 1))
step(("event_type", "ENTER_DEBATE"), ("debate_id", 1))
step(("event_type", "GO_TO_CLAIM"), ("claim_id", 1))
step(("event_type", "SUBMIT_EDIT_CLAIM_DESCRIPTION"), ("claim_description", root[8]))
step(("event_type", "SET_VOICE_CAMP"), ("claim_id", 1), ("voice_camp", CAMP[root[3]]))
if source_kind(root[6]):
    step(("event_type", "SET_SOURCE_KIND"), ("claim_id", 1), ("source_kind", source_kind(root[6])))
step(("event_type", "SET_CONCLUSION"), ("claim_id", 1), ("conclusion", CONCLUSION["root"]))
step(("event_type", "SET_LIST_LINE"), ("claim_id", 1), ("list_label", CARD_LABEL[root[0]]))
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
    if key in LIST_LINE:
        step(("event_type", "SET_LIST_LINE"), ("claim_id", next_id), ("list_label", LIST_LINE[key][0]),
             ("printed_size", LIST_LINE[key][1]))
    elif key in CARD_LABEL:
        step(("event_type", "SET_LIST_LINE"), ("claim_id", next_id), ("list_label", CARD_LABEL[key]))
    next_id += 1
lines.append("steps {")
lines.append(f'  expectations {{ check_type: "COLLECTION_SIZE" expected_count: {next_id - 1} }}')
lines.append("}")
io.open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
print(f"wrote {OUT}: {next_id - 1} claims, {sum(1 for n in N if n[5] == 'SUBDEBATE')} subdebates")
