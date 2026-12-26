"""Compare carrier crews and patrol positions on C05."""
import math
import sys

from campaign_trial import CampaignTrial
from check_opening_probe import require
from check_trial import probe_report

TRIAL = CampaignTrial("C05", 2, "cybran", "carrier", "SC2CARRIERS")
MOVIES = (11, 18, 26, 662, 669, 678)
TIMES = range(50, 826, 25)
# Entity ID, stored capacity, patrol bounds (x minimum, maximum, z minimum, maximum).
SHIPS = ((1048669, 11, 470, 535, 765, 865),
         (1048670, 15, 690, 755, 710, 790),
         (1048671, 15, 490, 585, 460, 535))


def observations(text, pc=False):
    events = TRIAL.events(text, pc, 104)
    require([s for s in events if s.startswith("MOVIE ")] ==
            [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(MOVIES, 1)], "Unexpected dialogue")
    require([s for s in events if not s.startswith(("MOVIE ", "SHIP "))] == [
        "GOAL 12 Objective0 (0/1)", "GOAL 12 Objective1 (0/3)"], "Incorrect carrier objectives")
    samples = [s.split() for s in events if s.startswith("SHIP ")]
    require(len(samples) == len(SHIPS)*len(TIMES), "Incomplete patrol samples")
    for index, f in enumerate(samples):
        time, ship = divmod(index, len(SHIPS))
        entity, capacity, left, right, top, bottom = SHIPS[ship]
        require(len(f) == 9 and int(f[1]) == TIMES[time] and int(f[2]) == ship+1, "Patrol timing or order")
        require(list(map(int, f[3:7])) == [entity, capacity, capacity, 7000], "Carrier crew or health")
        x, z = map(float, f[7:])
        require(math.isfinite(x) and math.isfinite(z) and left < x < right and top < z < bottom,
                "Carrier outside patrol area")
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    return TRIAL.compare(observations, pc, native)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
