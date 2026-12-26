"""Compare I05 Space Temple capture, ownership, objective and research timing."""
import math
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import probe_report

PC_START = "SC2OP START /maps/SC2_CA_I05/SC2_CA_I05.scmap 73531 4 2 true illuminate true"
NATIVE_START = "new SC2_CA_I05 tick 0 armies 4 difficulty 2 skip 1"
MOVIES = (14, 21, 28, 36, 43, 51, 58, 66, 73, 114, 614, 679, 686)
TIMES = (*range(125, 660, 5), *range(660, 722))


def observations(text, pc=False):
    rows = [s.removeprefix("info: ") for s in text.splitlines()]
    prefix = ("SC2OP START ", "SC2TEM ") if pc else ("new ", "SC2TEM ", "stockmissions ")
    markers = [s for s in rows if s.startswith(prefix)]
    start, end = (PC_START, "SC2TEM EXIT") if pc else (NATIVE_START, "stockmissions temple passed")
    require(markers[:1] == [start] and markers[-1:] == [end], "Incomplete temple test")
    require(not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", text),
            "Unexpected callback failure")
    events = [s.removeprefix("SC2TEM ") for s in markers[1:-1]]
    require(len(events) == 189, "Missing or extra temple events")
    require([s for s in events if s.startswith("MOVIE ")] ==
            [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(MOVIES, 1)], "Unexpected dialogue")
    require([s for s in events if not s.startswith(("MOVIE ", "STEP "))] == [
        "GOAL 15 Objective0 (0/1)", "GOAL 121 Objective1 (0/1)",
        "ORDER 125 21 3145752 27000 false", "GOAL 621 Objective2 (0/1)",
        "OWN 679 23 false", "GOAL 679 Objective1 (1/1)", "END 721 23 true false"],
        "Unexpected capture order, ownership or objective")
    steps = [s.split() for s in events if s.startswith("STEP ")]
    require(len(steps) == len(TIMES), "Missing commander samples")
    previous = 0
    for tick, f in zip(TIMES, steps):
        require(len(f) == 9 and f[1:3] == [str(tick), str(tick-125)], "Unexpected sample time")
        x, y, z, rp = map(float, (*f[3:6], f[8]))
        require(all(map(math.isfinite, (x, y, z, rp))), "Invalid commander sample")
        require(380 < x < 402 and 141 < y < 143 and 694 < z < 715, "Commander outside capture route")
        if tick == 125:
            require(399 < x < 400 and 713 < z < 714, "Wrong initial position")
        if tick >= 235:
            require(382 < x < 383 and 695 < z < 696, "Commander moved away from temple")
        require(f[6:8] == (["-1", "false"] if tick < 679 else ["23", "true"]),
                "Unexpected ownership or completion")
        require(20 <= rp < 21 if tick < 712 else 23 <= rp < 24, "Unexpected research balance")
        if tick == 712:
            require(3 < rp-previous < 3.01, "Missing three-point reward")
        previous = rp
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    left, right = observations(pc, True), observations(native)
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match", operation="SC2_CA_I05",
                checks=checks, pc=left, x64=right)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
