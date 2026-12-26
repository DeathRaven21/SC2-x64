"""Verify the original UI pause and its recorded beat during x64 playback."""
import re
import sys

from check_opening_probe import require
from check_outcome_probe import run_report
from check_trial import probe_rows


def extract(text, pattern):
    matches = re.findall(pattern, text)
    require(len(matches) == 1, "Missing or repeated replay status")
    return tuple(map(int, matches[0]))


def compare(pc, x64):
    rows = list(probe_rows(pc, "SC2PAUSE"))
    require(len(rows) == 7 and [row[0] for row in rows] == ["request", *(["hold"]*4), "resume", "finish"]
            and all(len(row) == 3 and row[1].isdigit() for row in rows)
            and [row[2] for row in rows] == list("0111100"), "Incomplete UI pause sequence")
    request, *held, resume, finish = (int(row[1]) for row in rows)
    require(32 <= request <= min(held) and held == sorted(held) and held[-2:] == [resume, resume]
            and resume < finish and finish >= 160, "No stable paused tick or resumed play")
    pause, before, frozen = extract(x64, r"PC replay pause step (\d+) previous (\d+) tick (\d+)")
    start, last, after = extract(x64, r"PC replay resume step (\d+) previous (\d+) tick (\d+)")
    steps, total, ticks, paused, commands, sent = extract(x64,
        r"PC replay steps (\d+)/(\d+) ticks (\d+) opening 1 paused (\d+) stopped 0 commands (\d+)/(\d+)")
    matched, reports = extract(x64, r"PC sync matched (\d+) different 0 total (\d+) first -1 notices 0\b")
    require(steps == total == ticks+1 and paused == 1 and commands == sent and 0 < matched == reports
            and ticks >= finish and 0 < pause < start <= total, "Incomplete replay or mismatch")
    same = pause+1 == start and before == frozen == last == resume and after == resume+1
    return dict(status="match" if same else "different", pc=dict(request=request, held=held, resume=resume,
                finish=finish), x64=dict(pause_step=pause, tick=frozen, next_tick=after, steps=steps,
                ticks=ticks, reports=reports))


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
