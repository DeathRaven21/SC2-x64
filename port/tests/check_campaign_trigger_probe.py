"""Compare a controlled campaign event sequence against the same original PC mission."""
import math
import re
import sys

from campaign_trial import CampaignTrial
from check_opening_probe import require
from check_trial import probe_report

# Operation, army count, observations before exit, last tick, dialogue lines.
CASES = {
    "outpost": ("U02", 3, 86, 1180, 26),
    "takeover": ("U04", 5, 48, 870, 23),
    "silos": ("U05", 3, 81, 8080, 22),
    "relays": ("U06", 4, 60, 1825, 38),
    "blockade": ("I01", 4, 53, 1090, 5),
}
WIDTHS = {
    "outpost": dict(START=9, HIT=4, CLEARED=8, PHASE=7, END=8),
    "takeover": dict(START=5, HIT=4, ENTER=6, CLEAR=4, TAKE=5, LEAVE=3, RESET=3, RETURN=3, END=6),
    "silos": dict(PHASE=10, DEFEND=4, HIT=6, BELOW=4, END=11),
    "relays": dict(ENTRY=4, PHASE=9, HIT=5, END=10),
    "blockade": dict(START=7, BEFORE=4, AFTER=6, WARN=3, SHIP=4, LONE=5, RESULT=5, END=6),
}


def trial(name):
    level, armies = CASES[name][:2]
    return CampaignTrial(level, armies, "illuminate" if level == "I01" else "uef", name, "SC2STAGE")


def milestones(name, rows):
    def items(kind):
        return [r for r in rows if r[0] == kind]

    def ticks(kind):
        return [int(r[1]) for r in items(kind)]

    def goals(index):
        return [r[3] for r in items("GOAL") if r[2] == f"Objective{index}"]

    def progress(index, total):
        require(goals(index) == [f"({j}/{total})" for j in range(total + 1)],
                f"Objective {index} did not advance from zero through {total}")

    last = rows[-1]
    if name == "outpost":
        progress(1, 9)
        progress(0, 15)
        require(ticks("HIT") == [*range(170, 197, 3), *range(280, 325, 3)]
                and len({r[2] for r in items("HIT")}) == 24, "Incorrect outpost targets")
        require([r[2:7] for r in items("CLEARED")] ==
                [["9", "active", "done", "-", "-"], ["15", "done", "done", "-", "-"]],
                "Gunships must fall before the outpost")
        require(last[2:7] == ["done", "done", "active", "active", "5"]
                and goals(3) == ["(0/5)"] and goals(4) == ["(0/4)"], "Next objectives missing")
    elif name == "takeover":
        progress(1, 2)
        require(ticks("HIT") == [180, 205] and items("CLEAR") == [["CLEAR", "385", "16", "444444"]],
                "Incorrect gantry defenders")
        require([r[2] for r in items("TAKE")] ==
                ["444444", "544444", "554444", "444444", "544444", "554444",
                 "555444", "555544", "555554", "555555", "555555"], "Incomplete rollback or retry")
        require(ticks("LEAVE") == [418] and ticks("RESET") == [429] and ticks("RETURN") == [464]
                and last[2:5] == ["555555", "done", "active"], "Second gantry did not unlock")
    elif name == "silos":
        progress(3, 2)
        require(ticks("DEFEND") == list(range(200, 8001, 200)) and
                all(0 < float(r[2]) < 100000 and 0 <= float(r[3]) < 10000 for r in items("DEFEND")),
                "Missing or invalid commander state")
        require(ticks("HIT") == [7300, 7575] and [r[2:] for r in items("BELOW")] ==
                [["79", "0"], ["79", "1"]], "Silo damage threshold")
        # One dialogue return can differ by a beat. Keep its exact tick in
        # the event log so the comparison reports the first difference.
        phase = ticks("PHASE")
        require(len(phase) == 9 and phase[:4] == [170, 5512, 6912, 6926]
                and phase[4] in (7114, 7115) and phase[5:] == [7300, 7301, 7575, 7576]
                and last[2:6] == ["done", "active", "done", "false"]
                and last[7:10] == ["dead", "dead", "2"], "Evacuation or silo progression")
    elif name == "relays":
        progress(0, 1)
        progress(1, 3)
        require(ticks("ENTRY") == [175] and ticks("HIT") == [690, 905, 1180]
                and len({r[2] for r in items("HIT")}) == 3, "Missing relay attack")
        require([int(r[1]) for r in items("GOAL") if r[2] == "Objective1"] == [366, 740, 945, 1230]
                and last[2:9] == ["done", "done", "active", "dead", "dead", "dead", "81500"],
                "Reactor objective or relay timers")
    else:
        require(items("BEFORE") == [["BEFORE", "211", "75010", "active"]]
                and items("WARN") == [["WARN", "240", "74984"]], "Blockade damage")
        require(ticks("SHIP") == [*range(298, 741, 13), 1050] and len({r[2] for r in items("SHIP")}) == 36,
                "Armada must contain 36 distinct targets")
        require(items("LONE") == [["LONE", "970", "1", "active", "74984"]]
                and ticks("RESULT") == [1050, 1051, 1055, 1060, 1070]
                and [r[2:] for r in items("RESULT")] == [["0", "active", "0"]] + [["0", "done", "1"]] * 4
                and last[2:5] == ["0", "done", "74984"], "Victory callback for the last ship")


def verify_clock(text, rows, end, required):
    """Keep historical comparisons readable, but validate every controlled reply in a new run."""
    records = [s.removeprefix("info: ") for s in text.splitlines()]
    clock = [s for s in records if s.startswith("SC2CLOCK ")]
    if not clock and not required:
        return False
    # The mission thread emits END before the final frame resets the sync table.
    expected = [f"SC2CLOCK REPLY {int(r[1])+6} {r[2]}" for r in rows
                if r[0] == "MOVIE" and int(r[1])+6 < end]
    require(clock == ["SC2CLOCK START", *expected], "Missing, early or repeated movie reply")
    return True


def observations(text, pc=False, name=None, *, require_clock=False):
    if name is None:
        matches = [k for k in CASES if (trial(k).pc if pc else trial(k).native) in text]
        require(len(matches) == 1, "Expected one known campaign mission")
        name = matches[0]
    require(name in CASES, "Unknown mission event test")
    _, _, count, end, movies = CASES[name]
    events = trial(name).events(text, pc, count)
    rows = [event.split() for event in events]
    widths = dict(WIDTHS[name], MOVIE=3, GOAL=4)
    require(all(len(r) == widths.get(r[0]) for r in rows), "Missing or malformed event fields")
    require([r[1] for r in rows if r[0] == "END"] == [str(end)] and rows[-1][0] == "END",
            "Missing final mission state")
    require([r[2] for r in rows if r[0] == "MOVIE"] == [f"DIALOG_ID_{i}" for i in range(1, movies + 1)],
            "Missing or repeated dialogue")
    for r in rows:
        if r[0] == "GOAL":
            require(re.fullmatch(r"Objective\d+", r[2]) and re.fullmatch(r"\(\d+/\d+\)", r[3]),
                    "Invalid objective progress")
        if r[0] in ("HIT", "SHIP", "ENTRY"):
            require(r[2].isdigit(), "Invalid entity ID")
    require(math.isfinite(float(rows[-1][-1])) and float(rows[-1][-1]) >= 0, "Invalid research total")
    milestones(name, rows)
    if verify_clock(text, rows, end, require_clock) and name == "silos":
        movies = {r[2]: int(r[1]) for r in rows if r[0] == "MOVIE"}
        require(movies["DIALOG_ID_14"] == 7043 and movies["DIALOG_ID_22"] == 7591
                and [r[1] for r in rows if r[0] == "PHASE"][4] == "7115",
                "Silo mission diverged after the short transmission")
    return {f"event{i:03}": event for i, event in enumerate(events)}


def compare(pc, native):
    matches = [k for k in CASES if trial(k).pc in pc]
    require(len(matches) == 1, "Missing or ambiguous original mission")
    name = matches[0]
    require_clock = any(line.removeprefix("info: ").startswith("SC2CLOCK ")
                        for log in (pc, native) for line in log.splitlines())

    def parse(text, original=False):
        return observations(text, original, name, require_clock=require_clock)

    return trial(name).compare(parse, pc, native)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
