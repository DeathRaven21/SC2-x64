"""Check the four skirmish research pages visited after opening Land."""
import re


PAGES = ("air", "naval", "structures", "commander")
CONTENT = {
    "uef": [(23, 21), (16, 13), (25, 24), (25, 23)],
    "cybran": [(17, 16), (18, 17), (19, 18), (21, 19)],
    "illuminate": [(17, 15), (0, 0), (22, 20), (20, 18)],
}


def research_groups(report, faction):
    """Return the populated layout count, including the initial Land page."""
    pages = re.findall(r"^Research (\w+) nodes (\d+) links (\d+)\r?$", report, re.M)
    if [name for name, _, _ in pages] != [page.upper() for page in PAGES]:
        raise ValueError(f"Missing, repeated or out-of-order {faction} research tabs")
    counts = [(int(nodes), int(links)) for _, nodes, links in pages]
    if counts != CONTENT[faction]:
        raise ValueError(f"Unexpected {faction} research nodes and links {counts}")
    return 1 + sum(nodes > 0 for nodes, _ in counts)
