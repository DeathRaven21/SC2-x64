"""Compare the 45-unit Unsafe Landing wave, its objective, and the I02 reward."""
from collections import Counter
import math
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import probe_report

PC_START = "SC2OP START /maps/SC2_CA_I02/SC2_CA_I02.scmap 73531 3 2 true illuminate true"
NATIVE_START = "new SC2_CA_I02 tick 0 armies 3 difficulty 2 skip 1"
END = "stockmissions landing passed"


def observations(text, pc=False):
    lines = [s.removeprefix("info: ") for s in text.splitlines() if s]
    if pc:
        markers = [s for s in lines if s.startswith(("SC2OP START ", "SC2LAND "))]
        require(markers[:1] == [PC_START] and markers[-1:] == ["SC2LAND EXIT"],
                "Missing original I02 launch or exit")
    else:
        require(not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", text),
                "Unexpected callback failure in Unsafe Landing")
        markers = [s for s in lines if s.startswith(("new ", "SC2LAND ", "stockmissions "))]
        require(markers[:1] == [NATIVE_START] and markers[-1:] == [END], "Incomplete I02 run")
    rows = [s.removeprefix("SC2LAND ") for s in markers[1:-1]]
    require(len(rows) == 148 and rows[0] == "START 12 1", "Missing or extra events in Unsafe Landing")
    roster = {}
    for row in rows[1:46]:
        m = re.fullmatch(r"UNIT ([0-9]+) (uil0101|uil0103)", row)
        require(m and int(m[1]) >> 20 == 1 and int(m[1]) not in roster, "Wrong or duplicate attacker")
        roster[int(m[1])] = m[2]
    require(Counter(roster.values()) == {"uil0101": 28, "uil0103": 17}, "Wrong enemy platoons")
    losses = {}
    progress = []
    last = 12
    done = None
    for row in rows[46:-9]:
        parts = row.split()
        require(len(parts) >= 3 and parts[1].isdecimal(), "Malformed wave event")
        tick = int(parts[1])
        require(tick >= last, "Reordered objective timeline")
        last = tick
        if parts[0] == "LOSS":
            require(len(parts) == 3 and parts[2].isdecimal(), "Malformed loss")
            target = int(parts[2])
            require(target in roster and target not in losses, "Lost an unknown or repeated attacker")
            losses[target] = tick
        elif parts[0] == "DONE":
            require(done is None and len(losses) == 45 and parts[2:] == ["45"], "Premature completion")
            done = tick
        elif parts[0] == "GOAL" and parts[2] == "progress":
            n = len(progress)
            require(n <= len(losses) and parts[3:] == [f"({n}/45)"], "Incorrect objective counter")
            progress.append(tick)
        else:
            require(done == tick and parts[0] == "GOAL" and parts[2:] == ["complete", "complete"]
                    and len(progress) == 46, "Unexpected wave event")
    require(len(losses) == 45 and done == max(losses.values()) and progress == [12, *losses.values()],
            "Objective did not track actual deaths on every tick")
    require(rows[-9] == f"SECOND {done + 40} 6 uix0101", "Wrong phase transition or defender")
    research = []
    for offset, row in enumerate(rows[-8:], 68):
        match = re.fullmatch(r"RESEARCH ([0-9]+) ([0-9]+(?:\.[0-9]+)?)", row)
        require(match and int(match[1]) == done + offset, "Missing research sample")
        research.append(float(match[2]))
    for index, (a, b) in enumerate(zip(research, research[1:]), 1):
        require(math.isclose(b - a, 5.0008 if index == 5 else .0008, rel_tol=0, abs_tol=.000003),
                "Unexpected timing or amount for the five-point research reward")
    return {f"event{i:03}": value for i, value in enumerate(rows)}


def compare(pc, native):
    left = observations(pc, pc=True)
    right = observations(native)
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match", operation="SC2_CA_I02",
                checks=checks, pc=left, x64=right)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
