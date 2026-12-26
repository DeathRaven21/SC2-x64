"""Compare the C04 active Soul Ripper count and the Sultan of Soul award."""
import math
import sys

from campaign_trial import CampaignTrial
from check_opening_probe import require
from check_trial import probe_report

TRIAL = CampaignTrial("C04", 4, "cybran", "soul", "SC2SOUL")
MOVIES = (11, 19, 26, 33)
TIMES = (*range(120, 270, 5), *range(270, 316), *range(320, 361, 5))


def observations(text, pc=False):
    events = TRIAL.events(text, pc, 97)
    require([s for s in events if s.startswith("MOVIE ")] ==
            [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(MOVIES, 1)], "Unexpected dialogue")
    require([s for s in events if not s.startswith(("MOVIE ", "STEP "))] == [
        "GOAL 12 Objective0 (0/3)", "CREATE 125 1", "CREATE 155 12", "CREATE 185 17", "REMOVE 215 1",
        "CREATE 245 18", "CREATE 275 19", "END 361 true"], "Unexpected unit, goal or result")
    samples = [s.split() for s in events if s.startswith("STEP ")]
    require(len(samples) == len(TIMES), "Incomplete Soul Ripper samples")
    previous = None
    for tick, f in zip(TIMES, samples):
        require(len(f) == 5 and int(f[1]) == tick, "Incorrect sample time")
        active = sum(tick >= t for t in (125, 155, 185, 245, 275)) - (tick > 215)
        require(int(f[2]) == active, "Incorrect active Soul Ripper count")
        require(f[3] == ("true" if tick >= 276 else "false"), "Incorrect award time")
        points = float(f[4])
        require(math.isfinite(points) and 17 < points < 23, "Invalid research balance")
        if previous is not None:
            bonus = 5 if tick == 309 else 0
            require(bonus < points-previous < bonus+.005, "Incorrect research award or income")
        previous = points
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    return TRIAL.compare(observations, pc, native)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
