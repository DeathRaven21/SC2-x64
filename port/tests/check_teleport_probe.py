"""Check teleport orders, energy charges, cooldown, motion and incoming fire on I03."""
import math
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import probe_report

PC_START = "SC2OP START /maps/SC2_CA_I03/SC2_CA_I03.scmap 73531 4 2 true illuminate true"
NATIVE_START = "new SC2_CA_I03 tick 0 armies 4 difficulty 2 skip 1"
ORDERS = {0: (464, 540), 35: (427, 565), 135: (427, 565)}


def observations(text, pc=False):
    rows = [s.removeprefix("info: ") for s in text.splitlines()]
    prefix = ("SC2OP START ", "SC2WARP ") if pc else ("new ", "SC2WARP ", "stockmissions ")
    markers = [s for s in rows if s.startswith(prefix)]
    start, end = (PC_START, "SC2WARP EXIT") if pc else (NATIVE_START, "stockmissions teleport passed")
    require(markers[:1] == [start] and markers[-1:] == [end], "Incomplete teleport run")
    require(not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", text),
            "Unexpected callback failure")
    events = [s.removeprefix("SC2WARP ") for s in markers[1:-1]]
    require(len(events) == 192 and events[-1] == "END 482 false", "Missing events or dead commander")
    times = (34, 41, 49, 57, 284)
    require(events[:5] == [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(times, 1)],
            "Unexpected I03 dialogue")
    require(events[5:7] == ["START 292 uil0001 21 true", "TECH 301 true"], "Unexpected teleport research")
    index = 7
    cost = 0
    lowest = 20000
    for j in range(181):
        if j in ORDERS:
            x, z = ORDERS[j]
            require(events[index] == f"ORDER {301+j} {x} {z} nil", "Unexpected teleport request")
            index += 1
        fields = events[index].split()
        index += 1
        require(len(fields) == 9 and fields[:3] == ["POSE", str(301+j), str(j)], "Missing teleport frame")
        sample = tuple(map(float, fields[3:]))
        require(all(map(math.isfinite, sample)), "Invalid teleport sample")
        x, y, z, hp, energy, rp = sample
        if j < 13:
            require(428 < x < 429 and 565 < z < 566, "Moved before teleport")
        elif j < 124:
            require((x, z) == (464, 540), "Wrong arrival or premature return")
        else:
            require((x, z) == (427, 565), "Return teleport failed")
        if j - 1 in ORDERS:
            cost += 300
        require(energy == 2300 + .5*j - cost, "Unexpected teleport charge")
        require(36 <= y <= 39 and 0 < hp <= 20000 and 6 <= rp < 7, "Invalid commander or economy")
        lowest = min(hp, lowest)
    require(lowest < 16000, "Expected the commander to come under fire")
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    left, right = observations(pc, True), observations(native)
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match", operation="SC2_CA_I03",
                checks=checks, pc=left, x64=right)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
