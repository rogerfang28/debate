# What kind of source each address is (debate.Source.kind), for the climate
# generators: "paper" for a peer-reviewed journal paper in any copy of it (the
# journal's page, a DOI, an author's or a course's copy of the published
# paper), "assessment" for a major scientific assessment (the IPCC, the U.S.
# national climate assessments, the National Academies, the Royal Society with
# the NAS), "" for anything else: blogs, columns, news, press releases, agency
# web pages, testimony, preprints and reports that were not peer-reviewed.
#
# Reviewed by hand, address by address, 2026-12-06. Preprints (arXiv,
# EGUsphere) count as "", even where a later version was published, because
# the copy cited is the preprint. A reply resting on a figure from a "paper" or
# an "assessment" is one OneSided.h calls checkable.
import re

ASSESSMENT_HOSTS = (
    "ipcc.ch", "climatechange2013.org", "science2017.globalchange.gov", "nationalacademies.org",
    "royalsociety.org",
)
PAPER_HOSTS = (
    "doi.org", "iopscience.iop.org", "cp.copernicus.org", "acp.copernicus.org", "journals.plos.org",
    "frontiersin.org", "pmc.ncbi.nlm.nih.gov", "int-res.com", "econpapers.repec.org", "ideas.repec.org",
    "sciencepublishinggroup.com", "scitechnol.com",
)
# Copies of published, peer-reviewed papers on other sites, each checked.
PAPER_URLS = {
    "https://link.springer.com/article/10.1007/s11191-013-9647-9",  # Legates et al., Science & Education 2015
    "https://digitalcommons.mtu.edu/chemistry-fp/69",  # Cook et al., reply to Tol, Energy Policy 2014
    "https://www.research.ed.ac.uk/en/publications/consensus-on-consensus",  # prefix; see below
    "http://theoval.cmp.uea.ac.uk/publications/pdf/ef2011a.pdf",  # Cawley, Energy & Fuels 2011
    "https://psl.noaa.gov/csi/images/GRL2009_ClimateWarming.pdf",  # Easterling & Wehner, GRL 2009
    "https://courses.seas.harvard.edu/climate/seminars/pdfs/Shakunetal2012.pdf",  # Shakun et al., Nature 2012
    "https://www.droyer.wescreates.wesleyan.edu/PhanCO2(GCA).pdf",  # Royer, GCA 2006
    "http://www.meteo.psu.edu/holocene/public_html/Mann/articles/articles/MannEtAlGRL14.pdf",
    "http://www.meteo.psu.edu/holocene/public_html/Mann/articles/articles/MannEtAlScience21.pdf",
    "https://projects.ral.ucar.edu/rc4a/millennium/refs/Wahl_ClimChange2007.pdf",  # Climatic Change 2007
    "https://www.atmosp.physics.utoronto.ca/~dbj/PHY392/lindzen_etal2001_iris.pdf",  # BAMS 2001
    "https://centaur.reading.ac.uk/80629/1/Booth_etal_comment.pdf",
    "https://www.nature.com/articles/s41586-023-06444-3",
    "https://www.nature.com/articles/s41467-017-02082-2",
    "https://www.nature.com/articles/ngeo2414",
    "https://www.nature.com/articles/nature05699",
    "https://www.nature.com/articles/nature14240",
    "https://www.giss.nasa.gov/pubs/abs/sc05400j.html",  # Schmidt et al., JGR 2010
    "https://ntrs.nasa.gov/api/citations/19990042165/downloads/19990042165.pdf",  # Hansen et al., JGR 1999
    "https://mural.maynoothuniversity.ie/6534/1/PT_separating%20signal.pdf",  # Santer et al., JGR 2011
    # Berry, Int. J. Atmos. Oceanic Sci. 2019, his own copy; exact, so a reader comment under it
    # (its #comment_ address) is not counted as the paper.
    "https://edberry.com/human-co2-emissions-have-little-effect-on-atmospheric-co2/",
}
PAPER_PREFIXES = (
    "https://courses.seas.harvard.edu/climate/eli/Courses/global-change-debates/Sources/Iris-effect/",  # BAMS, GRL, APJAS papers
    "https://rock.geosociety.org/",  # GSA Today articles and their comment and reply
    "https://www.research.ed.ac.uk/en/publications/consensus-on-c",  # Cook et al., ERL 2016
    "https://nora.nerc.ac.uk/id/eprint/11584/",  # Peterson, Connolley & Fleck, BAMS 2008
    "https://www.soest.hawaii.edu/oceanography/faculty/zeebe_files/",  # Köhler et al., Global and Planetary Change 2018
    "https://ntrs.nasa.gov/",
)
ASSESSMENT_PREFIXES = (
    "https://eli.lehigh.edu/sites/eli.lehigh.edu/files/whatgreenh",  # IPCC AR4 FAQ 1.3, a copy
)


def host(url):
    url = re.sub(r"^https?://web\.archive\.org/web/[^/]*/", "", url)
    return re.sub(r"^https?://(www\.)?", "", url).split("/")[0]


def kind(url):
    if not url:
        return ""
    h = host(url)
    if any(h == a or h.endswith("." + a) for a in ASSESSMENT_HOSTS):
        return "assessment"
    if url.startswith(ASSESSMENT_PREFIXES):
        return "assessment"
    if any(h == a or h.endswith("." + a) for a in PAPER_HOSTS):
        return "paper"
    if url in PAPER_URLS or url.startswith(PAPER_PREFIXES):
        return "paper"
    return ""
