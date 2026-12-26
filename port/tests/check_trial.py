"""Shared validation for controlled two-army simulation tests."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

from check_opening_probe import markers, require
from check_outcome_probe import difference

EXPECTED = [
    ["SEED", "73531"],
    ["S", "1", "ARMY_1", "1", "1", "1", "true", ""],
    ["S", "2", "ARMY_2", "2", "1", "2", "false", "Normal"],
]
MAP = "/maps/sc2_mp_001/sc2_mp_001.scmap"


def probe_rows(text, tag, expected=EXPECTED, expected_map=MAP):
    require([row for _, row in markers(text)] == expected, "Wrong seed or seats")
    maps = re.findall(r'(?:PC launch|Map loader) (\S+?\.scmap)\b', text, re.I)
    require(maps and {name.lower() for name in maps} == {expected_map}, "Wrong or missing map")
    marker = re.compile(r"(?<!\S)" + re.escape(tag) + r"(?:\s|$)")
    for n, line in enumerate(text.splitlines(), 1):
        match = marker.search(line)
        if match:
            fields = line[match.end():].split()
            require(fields and "\ufffd" not in line, f"Malformed {tag} line {n}")
            yield fields


def finish(rows, last_tick):
    require(next(rows, None) == ["END", str(last_tick)] and next(rows, None) is None,
            "Missing or duplicate end marker")


def compare_trials(pc, x64, parse, expected_map=MAP):
    left, a = parse(pc)
    right, b = parse(x64)
    require(left.keys() == right.keys(), "Different scenarios")
    checks = {key: difference(left[key], right[key]) for key in left}
    return dict(status="different" if any(c["different"] for c in checks.values()) else "match",
                checks=checks, pc=a, x64=b, seed=73531, map=expected_map)


def playback_counts(x64, last_tick):
    """Check an uninterrupted command recording through the last probe tick."""
    sync = re.findall(r"^PC sync matched (\d+) different 0 total (\d+) first -1 notices 0\s*$", x64, re.M)
    steps = re.findall(r"^PC replay steps (\d+)/(\d+) ticks (\d+) .* commands (\d+)/(\d+) ", x64, re.M)
    require(len(steps) == 1 and len(set(steps[0][:3])) == 1 and int(steps[0][2]) >= last_tick
            and steps[0][3] == steps[0][4] and int(steps[0][3]) > 0, "Incomplete command playback")
    require(len(sync) == 1 and sync[0][0] == sync[0][1] and int(sync[0][0]) >= last_tick // 50,
            "Missing or mismatched PC checkpoints")
    return int(steps[0][3]), int(sync[0][0])


def probe_report(compare, description, argv=None, names=("pc", "x64", "player")):
    parser = argparse.ArgumentParser(description=description)
    for name in names:
        parser.add_argument(name, type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args(argv)
    try:
        logs = {name: getattr(args, name).read_bytes() for name in names}
        require(len(set(logs.values())) == len(names), "Need separate input logs")
        report = compare(*(data.decode("utf-8-sig", "replace") for data in logs.values()))
        report["sha256"] = {k: hashlib.sha256(v).hexdigest() for k, v in logs.items()}
        data = json.dumps(report, indent=2, sort_keys=True)
        if args.report:
            with args.report.open("x", encoding="utf-8") as output:
                output.write(data + "\n")
        print(data)
        return int(report["status"] != "match")
    except (OSError, ValueError) as exc:
        print(str(exc), file=sys.stderr)
        return 2


def player_world(text):
    require(re.search(r"^SC2_MP_001 1024 x 1024 water 1 ", text, re.M)
            and re.search(r"^finished \d+ callback_errors 0 fatal 0\s*$", text, re.M),
            "Missing complete x64 player exercise on SC2_MP_001")
