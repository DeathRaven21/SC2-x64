"""Compare C01 shield research, construction, the Brain and the research award."""
import math
import sys

from campaign_trial import CampaignTrial
from check_opening_probe import require
from check_trial import probe_report

TRIAL = CampaignTrial("C01", 3, "cybran", "brain", "SC2BRAIN")
MOVIES = (11, 18, 26, 33, 40, 47, 55, 131, 211, 611, 711, 718, 725, 2730)
TIMES = (*range(100, 2731, 50), *range(2731, 2772))


def observations(text, pc=False):
    events = TRIAL.events(text, pc, 120)
    require([s for s in events if s.startswith("MOVIE ")] ==
            [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(MOVIES, 1)], "Unexpected dialogue")
    require([s for s in events if not s.startswith(("MOVIE ", "STEP "))] == [
        "OPEN 75 16 2097152 10000", "GOAL 138 Objective1 (0/1)", "GOAL 218 Objective2 (0/1)",
        "RESEARCH 219", "BUY 528 CBB_BUILDTIME", "BUY 1483 CBB_HEALTH",
        "BUY 2533 CBU_SHIELDGENERATOR", "BUILD 2545 ucb0202", "CREATE 2548 0",
        "GOAL 2730 Objective1 (1/1)", "SHIELD 2731 0", "END 2776 true false false"],
        "Unexpected research, shield order or objective update")
    samples = [s.split() for s in events if s.startswith("STEP ")]
    require(len(samples) == len(TIMES), "Incomplete shield samples")
    previous = 0
    for tick, f in zip(TIMES, samples):
        require(len(f) == 11 and int(f[1]) == tick, "Incorrect sample tick")
        phase = 1 + sum(tick >= t for t in (528, 1483, 2533, 2545))
        require(int(f[2]) == phase, "Incorrect purchase order")
        x, z, hp, points, mass, energy = map(float, f[3:9])
        require(all(map(math.isfinite, (x, z, hp, points, mass, energy))), "Invalid sample")
        require(490 < x < 492 and 548 < z < 549 and hp == 10000, "Commander moved or Brain damaged")
        require(900 < mass < 1800 and 2200 < energy < 4700, "Invalid economy")
        require(f[9] == ("-1" if tick < 2548 else "0"), "Wrong shield entity")
        require(f[10] == ("true" if tick >= 2731 else "false"), "Incorrect shield state")
        require(0 <= points < 6, "Invalid research balance")
        if tick == 2763:
            require(5 <= points-previous < 5.01, "Missing shield reward")
        previous = points
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    return TRIAL.compare(observations, pc, native)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
