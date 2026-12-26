"""Compare the three commander deaths, ally protection and Bot Lord in I06."""
import math
import sys

from campaign_trial import CampaignTrial
from check_opening_probe import require
from check_trial import probe_report

TRIAL = CampaignTrial("I06", 6, "illuminate", "maddox", "SC2ALLY")
MOVIES = (14, 22, 29, 36, 44, 52, 59, 66, 251, 451, 458, 469, 476, 483, 490,
          588, 595, 651, 658, 802, 809, 817, 824, 832, 839, 847, 854, 863, 871, 879, 915)
TIMES = sorted([225, 252, 469, 696, *range(230, 901, 10)])


def observations(text, pc=False):
    events = TRIAL.events(text, pc, 112)
    require([s for s in events if s.startswith("MOVIE ")] ==
            [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(MOVIES, 1)], "Unexpected dialogue")
    require([s for s in events if not s.startswith(("MOVIE ", "STATE "))] == [
        "GOAL 15 Objective0 (0/3)", "HIT 250 1 2097152 uul0001", "GOAL 252 Objective0 (1/3)",
        "GOAL 264 Objective2 (0/2)", "HIT 450 2 4194304 ucl0001", "GOAL 469 Objective0 (2/3)",
        "HIT 650 3 3145728 uil0001", "GOAL 696 Objective0 (3/3)", "END 901 111011100"],
        "Incorrect commander order or objective")
    states = [s.split() for s in events if s.startswith("STATE ")]
    require(len(states) == len(TIMES), "Missing commander state")
    previous = 0
    for tick, f in zip(TIMES, states):
        require(len(f) == 5 and f[1] == str(tick), "Unexpected commander sample")
        # Dead commanders in order, then Maddox. The ally must survive.
        dead = sum(tick >= t for t in (252, 469, 696))
        require(f[2] == "1"*dead + "0"*(4-dead), "Wrong army or time of death")
        # The final controlled hit resolves protection and Bot Lord before
        # the death scene advances the kill counter. Victory is still pending.
        result = "00000" if tick < 650 else ("01100" if tick < 696 else "11100")
        require(f[3] == result, "Incorrect protection, bonus or victory state")
        rp = float(f[4])
        require(math.isfinite(rp) and 25 <= rp < 40 and rp >= previous, "Research balance")
        if tick in (290, 320, 500):
            require((3 if tick == 290 else 5) < rp-previous < (4 if tick == 290 else 6),
                    "Missing research reward")
        previous = rp
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    return TRIAL.compare(observations, pc, native)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
