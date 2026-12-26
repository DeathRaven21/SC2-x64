"""Compare original PC playback with the x64 session that wrote the factory replay."""
import re
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference, numbers, run_report
from check_trial import EXPECTED, finish, probe_rows

LAST = 1200


def parse(text, playback):
    # Replays read the seed and seats from the file, skipping skirmish setup.
    if playback:
        require(re.search(r"SC2REVERSE step \d+ replay true\b", text)
                and re.search(r"SC2REVERSE done 121\d\b", text), "Missing original replay confirmation")
    rows = probe_rows(text, "SC2QUEUE", [] if playback else EXPECTED)
    frames = {}
    for t in range(1, LAST+1):
        row = next(rows, [])
        require(len(row) == 15 and row[:2] == ["Q", str(t)] and row[2] in ("-1", "3")
                and row[7] in ("-", "BuildFactory"), f"Invalid queue sample at {t}")
        numbers(row[3:7] + row[8:])
        require(row[5] == str(int(301 <= t < 341 or 371 <= t < 391))
                and row[6] == str(int(331 <= t < 421)), f"Unexpected pause or repeat at {t}")
        frames[t] = row[2:]
    finish(rows, LAST)
    for t, count in ((300, 0), (311, 5), (321, 3), (436, 1), (451, 2), (LAST, 0)):
        require(uint(frames[t][2]) == count, f"Unexpected build quantity at {t}")
    require(frames[300][:2] == ["3", "1"] and frames[311][5] == "BuildFactory"
            and 0 < float(frames[371][8]) < float(frames[390][8]) < 1
            and frames[LAST][5:11] == ["-", "3", "3", "0", "1", "1"],
            "Missing completed factory, in-progress order or add-on")
    engineer = next((t for t, q in frames.items() if q[7] == "3"), None)
    module = next((t for t, q in frames.items() if q[10] == "1"), None)
    require(engineer and module and 451 < engineer < module, "Invalid order of completion")
    return frames, dict(engineer=engineer, module=module, initial_batch=5, final_quantity=1)


def compare(pc, x64):
    a, left = parse(pc, True)
    b, right = parse(x64, False)
    result = difference(a, b)
    return dict(pc=left, x64=right, checks=dict(queue=result),
                status="different" if result["different"] else "match")


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
