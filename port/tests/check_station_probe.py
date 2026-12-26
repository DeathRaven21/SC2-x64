"""Compare the first attack on Dr. Snyder's station in C03."""
import math
import sys

from campaign_trial import CampaignTrial
from check_opening_probe import require
from check_trial import probe_report

TRIAL = CampaignTrial("C03", 6, "cybran", "station", "SC2STATION")
MOVIES = (31, 38, 46, 53, 60, 67, 75, 82, 281)
TIMES = range(75, 556, 5)
HEALTH = {75: 109490, 250: 102815, 400: 94115, 405: 93745, 555: 82040}


def observations(text, pc=False):
    events = TRIAL.events(text, pc, 109)
    require([s for s in events if s.startswith("MOVIE ")] ==
            [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(MOVIES, 1)], "Unexpected dialogue")
    require([s for s in events if not s.startswith(("MOVIE ", "STEP "))] == [
        "OPEN 75 1048594 2 0", "GOAL 288 Objective1 (0/1)", "END 560 true 1"],
        "Unexpected station, objective progress or attack phase")
    samples = [s.split() for s in events if s.startswith("STEP ")]
    require(len(samples) == len(TIMES), "Incomplete attack samples")
    last = 110000
    for tick, f in zip(TIMES, samples):
        require(len(f) == 9 and int(f[1]) == tick, "Incorrect sample tick")
        require(f[2:5] == ["3", "21" if tick < 405 else "24", "3"], "Wrong force or cache count")
        hp, research, mass, energy = map(float, f[5:])
        require(all(math.isfinite(n) for n in (hp, research, mass, energy)), "Invalid sample")
        require(hp == HEALTH.get(tick, hp) and 0 < hp <= last, "Unexpected station damage")
        require(10 < research < 11 and 947 < mass < 996 and energy == 2187+(tick-75)*.5,
                "Unexpected economy")
        last = hp
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    return TRIAL.compare(observations, pc, native)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
