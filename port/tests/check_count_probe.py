"""Compare a commander self-destruct cancellation and the next complete timer."""
import sys

from check_opening_probe import require
from check_outcome_probe import run_report
from check_trial import compare_trials, finish, probe_rows


def parse(text):
    rows = probe_rows(text, "SC2COUNT")
    frames = {}
    for t in range(1, 109):
        row = next(rows, [])
        require(len(row) == 6 and row[:2] == ["T", str(t)], f"Missing timer sample {t}")
        running = 10 <= t < 28 or 38 <= t < 88
        state = ["1", str(int(running)), "0", "20000"] if t < 88 else ["0", "0", "1", "-1"]
        require(row[2:] == state, f"Unexpected countdown, commander or result at tick {t}")
        frames[t] = row[2:]
    finish(rows, 108)
    return dict(countdown=frames), dict(start=10, cancel=28, restart=38, defeat=88)


def compare(pc, x64):
    return compare_trials(pc, x64, parse)


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
