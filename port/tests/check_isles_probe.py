"""Check both AI path queries between every pair of Weddell Isles starts."""
from itertools import permutations
import sys

from check_opening_probe import require
from check_outcome_probe import numbers, run_report
from check_trial import EXPECTED, compare_trials, finish, probe_rows

ISLES = "/maps/sc2_mp_103/sc2_mp_103.scmap"
FOUR = [*EXPECTED, *[["S", str(i), f"ARMY_{i}", "2", "1", str(i), "false", "Normal"]
                     for i in (3, 4)]]
TICKS = (1, 15, 30)


def parse(text):
    rows = probe_rows(text, "SC2ISLES", FOUR, ISLES)
    starts, paths = {}, {}
    for t in TICKS:
        for i, j in permutations(range(1, 5), 2):
            row = next(rows, [])
            require(len(row) == 10 and row[:4] == ["P", str(t), str(i), str(j)],
                    f"Missing route {i} to {j} at tick {t}")
            numbers(row[4:8])
            for index, point in ((i, tuple(row[4:6])), (j, tuple(row[6:8]))):
                require(starts.setdefault(index, point) == point, "Army start moved")
            same_island = {i, j} in ({1, 4}, {2, 3})
            accessible = [str(int(same_island))]*2
            require(row[8:] == accessible, f"Unexpected route {i} to {j} at tick {t}")
            paths[t, i, j] = row[4:]
    finish(rows, TICKS[-1])
    require(len(set(starts.values())) == 4, "Repeated start")
    return dict(routes=paths), dict(ticks=TICKS, starts=starts, queries=2*len(paths))


def compare(pc, x64):
    return compare_trials(pc, x64, parse, ISLES)


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
