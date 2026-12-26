"""Compare replay pause, army following, rate, stopped observer and exit."""
import re
import sys

from check_opening_probe import require
from check_outcome_probe import run_report


def in_order(text, markers):
    start = 0
    for marker in markers:
        pos = text.find(marker, start)
        require(pos >= 0, f"Missing replay event {marker}")
        start = pos + len(marker)


def compare(pc, x64):
    steps = ["start"] + ["hold"] * 3 + ["resume", "first", "second", "again", "faster",
                                     "finish"] + ["held"] * 6
    rows = [line.split("SC2VIEW ", 1)[1].split() for line in pc.splitlines() if "SC2VIEW " in line]
    require(rows and rows.pop() == ["leaving"], "No PC exit request")
    require(all(len(row) == 6 for row in rows) and [row[0] for row in rows] == steps,
            "Incomplete PC replay controls")
    values = [tuple(map(int, row[1:])) for row in rows]
    ticks = [row[0] for row in values]
    require(ticks == sorted(ticks) and ticks[0] >= 12 and ticks[1] == ticks[2] == ticks[3] < ticks[4],
            "The original did not hold and resume")
    require(all(replay == 1 and paused == int(step == "hold") for step, (_, replay, paused, _, _)
                in zip(steps, values)), "PC pause state or observer mode changed")
    require(all(row[3] == 0 for row in values[:8]) and all(row[3] == 10 for row in values[8:]),
            "PC speed change failed")
    require([row[4] for row in values[:9]] == [-1]*5 + [1, 2, 1, 1], "Wrong PC focus sequence")
    require(ticks[8] < 486 and ticks[9:] == [486]*7 and values[-1][4] == -1,
            "Missing PC stopped observer")
    # ExitGame relinquishes the camera and reconnects the front-end input
    # bindings. Do not use the application's process exit code as evidence.
    in_order(pc, ("SC2VIEW leaving", "CloseConnector", "Abandon Joystick Focus [WorldCamera]",
                  "Remapped Joystick Bindings", "Fidelity Value:"))
    in_order(x64, ("Title replay 485 ticks", "Replay remapped Tab pause",
                   "Replay menu, pause depth and keypad speed controls passed",
                   "Replay local army followed 0, 1 and 0", "Replay player tick 486 speed 10 "
                   "focus 4294967295 observer 255", "replay finished 486 beats 485 commands 20",
                   "Replay returned to title"))
    return dict(status="match", pc_pause=ticks[1], pc_resume=ticks[4],
                focus=[1, 2, 1], speed=10, recorded_beats=485, final_tick=486, stopped_focus=-1)


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
