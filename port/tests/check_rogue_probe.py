"""Compare the C02 Rogue Engineer capture and Master Thief bonus."""
import math
import sys

from campaign_trial import CampaignTrial
from check_opening_probe import require
from check_trial import probe_report

TRIAL = CampaignTrial("C02", 3, "cybran", "rogue", "SC2ROGUE")
MOVIES = (11, 18, 26, 34, 41, 48, 55, 62, 181, 361)
TIMES = (*range(125, 181, 4), *range(181, 262))


def observations(text, pc=False):
    events = TRIAL.events(text, pc, 109)
    require([s for s in events if s.startswith("MOVIE ")] ==
            [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(MOVIES, 1)], "Unexpected dialogue")
    require([s for s in events if not s.startswith(("MOVIE ", "STEP "))] == [
        "GOAL 12 Objective0 (0/1)", "ORDER 125 0 1048739 2", "END 261 true true",
        "GOAL 368 Objective2 (0/2)"], "Unexpected order, award or objective progress")
    samples = [s.split() for s in events if s.startswith("STEP ")]
    require(len(samples) == len(TIMES), "Incomplete capture samples")
    previous = None
    for tick, f in zip(TIMES, samples):
        require(len(f) == 8 and int(f[1]) == tick and int(f[2]) == tick-125, "Incorrect capture tick")
        require(f[3] == ("2" if tick < 181 else "3"), "Unexpected engineer count")
        require(f[4] == ("false" if tick < 182 else "true"), "Original engineer lifetime")
        require(f[5] == ("false" if tick < 181 else "true"), "Incorrect capture flag")
        require(f[6] == ("false" if tick < 189 else "true"), "Incorrect hidden objective")
        points = float(f[7])
        require(math.isfinite(points) and 5 <= points < 11, "Invalid research balance")
        if previous is not None:
            bonus = 5 if tick == 221 else 0
            require(bonus < points-previous < bonus+.004, "Incorrect research reward or income")
        previous = points
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    return TRIAL.compare(observations, pc, native)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
