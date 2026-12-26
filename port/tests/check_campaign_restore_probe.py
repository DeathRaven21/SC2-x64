"""Compare the same campaign save in the PC player and stockmissions --checkpoint."""
from itertools import zip_longest
import re
import sys

from check_opening_probe import require
from check_reload_probe import events
from check_team_restore_probe import DURATION, compare_frames
from check_trial import probe_report


def changes(log, start, pc):
    """Canonicalize objective changes at the end of each published UI tick."""
    active = {}
    previous = {}
    result = []
    last = start
    ended = False

    def publish():
        for tag in sorted(previous.keys() | active.keys()):
            if previous.get(tag) != active.get(tag):
                result.append((last, tag, active.get(tag)))
        previous.clear()
        previous.update(active)

    for line in log.splitlines():
        if "SC2CP " not in line:
            continue
        row = line.split("SC2CP ", 1)[1].split(" ", 2)
        require(not ended and len(row) >= 2 and row[1].isdigit(), "Malformed objective event")
        kind, tick = row[0], int(row[1])
        if kind == "END":
            require(not pc and len(row) == 2 and tick == start + DURATION + 1,
                    "Wrong checkpoint completion")
            ended = True
            continue
        require(len(row) == 3 and last <= tick <= start + DURATION, "Invalid objective tick")
        if tick != last:
            publish()
            last = tick
        tag, *data = row[2].split("|")
        require(re.fullmatch(r"Objective\d+", tag), "Missing objective tag")
        if kind == ("ADD" if pc else "STATE"):
            require(len(data) == 4 and all(data[i] for i in (0, 1, 3)) and "\ufffd" not in row[2],
                    "Missing objective type, title or status")
            require(not pc or tag not in active, "Duplicate objective")
            active[tag] = tuple(data)
        elif pc and kind == "SET":
            require(tag in active and len(data) == 2 and data[0] in ("complete", "progress", "delete"),
                    "Unknown objective update")
            if data[0] == "delete":
                del active[tag]
            else:
                values = list(active[tag])
                values[2 if data[0] == "progress" else 3] = data[1]
                active[tag] = tuple(values)
        else:
            require(not pc and kind == "REMOVED" and tag in active and not data, "Unexpected objective")
            del active[tag]
    publish()
    require((pc or ended) and result and result[0][0] == start, "Incomplete campaign objectives")
    return result


def dialogue(log, start):
    rows = events(log, "SC2FILM")
    if not rows:
        return [], []
    require(rows[0] == ["BEGIN", str(start)] and rows[-1] == ["END", str(start + DURATION)],
            "Incomplete dialogue trace")
    seen, finished, replies = set(), set(), []
    last = start
    for row in rows[1:-1]:
        require(len(row) >= 3 and row[1].isdigit() and last <= int(row[1]) <= start + DURATION
                and re.fullmatch(r"DIALOG_ID_[1-9]\d*", row[2]), "Invalid dialogue ID or time")
        last = int(row[1])
        if row[0] == "PLAY":
            require(len(row) == 5 and row[2] not in seen and re.fullmatch(r"\d+\.\d{5}", row[3])
                    and row[4].lower().startswith("/movies/"), "Invalid dialogue start")
            seen.add(row[2])
        else:
            require(len(row) == 3 and row[0] == "FINISH" and row[2] in seen
                    and row[2] not in finished, "Unmatched dialogue reply")
            finished.add(row[2])
            replies.append([row[1], row[2].split("_")[-1]])
    return rows, replies


def compare(pc, x64):
    header = re.findall(r"^loaded (SC2_CA_[UIC]0[1-6]) tick ([1-9]\d*) armies ([1-9]\d*) "
                        r"difficulty 2 skip 1\s*$", x64, re.M)
    require(len(header) == 1 and sum(s.startswith("loaded ") for s in x64.splitlines()) == 1,
            "Expected one normal campaign checkpoint with the introduction skipped")
    operation, tick, count = header[0]
    start, armies = int(tick), int(count)
    terrain = f"/maps/{operation}/{operation}.scmap".lower()
    require("OnPostLoad" in pc and "CloseConnector" in pc
            and {s.lower() for s in re.findall(r"Map loader (\S+?\.scmap)\b", pc, re.I)} == {terrain}
            and events(pc, "SC2LAB") == [["LOAD", tick], ["UI", tick],
                                         ["FINISH", str(start + DURATION + 11)]],
            "Missing PC restore, wrong operation or wrong ticks")
    report = compare_frames(pc, x64, start, armies)
    film, replies = dialogue(pc, start)
    actual, _ = dialogue(x64, start)
    if film or actual:
        require(film and actual, "Missing dialogue evidence")
        require(events(x64, "PC movie input") == replies, "Wrong input completion schedule")
        report["dialogue"] = {"played": len(film) - len(replies) - 2, "replies": len(replies)}
        if film != actual:
            report["status"] = "different"
            for left, right in zip_longest(film, actual):
                if left != right:
                    first = min(int(r[1]) for r in (left, right) if r)
                    report["first_difference"] = min(first, report["first_difference"] or first)
                    report["dialogue_difference"] = {"pc": left, "x64": right}
                    break
    a, b = changes(pc, start, True), changes(x64, start, False)
    report.update(operation=operation, armies=armies, objectives={"pc": len(a), "x64": len(b)})
    for left, right in zip_longest(a, b):
        if left != right:
            report["status"] = "different"
            first = min(r[0] for r in (left, right) if r)
            report["first_difference"] = min(first, report["first_difference"] or first)
            report["objective_difference"] = {"pc": left, "x64": right}
            break
    return report


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
