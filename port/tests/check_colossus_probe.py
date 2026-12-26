"""Compare the controlled I02 factory, dialogue and Colossus handoff sequence."""
import re
import sys

from check_landing_probe import PC_START, NATIVE_START
from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import probe_report


def observations(text, pc=False):
    rows = [s.removeprefix("info: ") for s in text.splitlines()]
    prefix = ("SC2OP START ", "SC2COL ") if pc else ("new ", "SC2COL ", "stockmissions ")
    markers = [s for s in rows if s.startswith(prefix)]
    start, end = (PC_START, "SC2COL EXIT") if pc else (NATIVE_START, "stockmissions Colossus passed")
    require(markers[:1] == [start] and markers[-1:] == [end], "Incomplete Colossus run")
    require(not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", text),
            "Unexpected simulation callback failure")
    events = [s.removeprefix("SC2COL ") for s in markers[1:-1]]
    ticks = []
    sequence = []
    movies = 0
    for line in events:
        fields = line.split()
        require(len(fields) >= 3 and fields[1].isdigit(), "Malformed Colossus event")
        ticks.append(int(fields[1]))
        if fields[0] == "MOVIE":
            movies += 1
            require(fields[2:] == [f"DIALOG_ID_{movies}"], "Wrong dialogue ID")
        else:
            sequence.append(line)
    require(movies == 31 and ticks == sorted(ticks), "Missing dialogue or reordered events")
    require(len(sequence) == 51 and sequence[0:2] == ["GOAL 1152 Objective1 progress (0/6)", "START 1190 true 6"],
            "Invalid phase two start")
    ids = set()
    for i in range(1, 7):
        tick = 1190 + 9 * (i - 1)
        kind = "uib0002" if i in (1, 6) else "uib0001"
        target = re.fullmatch(f"FACTORY {tick} {i} {kind} ([0-9]+)", sequence[2*i])
        require(target and int(target[1]) >> 20 == 1 and target[1] not in ids, "Invalid factory target")
        ids.add(target[1])
        require(sequence[2*i+1] == f"GOAL {tick} Objective1 progress ({i}/6)", "Factory loss or counter delayed")
    require(sequence[14:19] == [
        "GOAL 1235 Objective1 complete complete", "GOAL 1408 Objective2 progress (0/1)",
        "GOAL 1441 Objective3 progress (0/1)", "REVEAL 1442 true uix0111",
        "BASE 1442 start 60000 0 48 0 11",
    ], "Wrong Colossus reveal or initial forces")
    for i, health in enumerate((42600, 42000, 41990, 41400, 41000)):
        for step in range(6):
            frame = i * 6 + step
            # OnDamaged runs before the hit. During the transfer tick both
            # army lists contain the structures. The old list clears next.
            ownership = "0 48 0 11" if i < 4 else ("48 48 11 11" if step == 0 else "48 0 11 0")
            expected = f"BASE {1442+frame} {i+1}-{step} {health+15*step} {ownership}"
            require(sequence[19+frame] == expected, f"Health or base ownership changed at {1442+frame}")
    require(sequence[-2:] == ["BASE 1481 end 41225 48 0 11 0", "END 1481 false"], "Missing transfer result")
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    left, right = observations(pc, True), observations(native)
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match", operation="SC2_CA_I02",
                checks=checks, pc=left, x64=right)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
