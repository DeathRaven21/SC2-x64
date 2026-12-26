"""Compare the controlled Seton's Clutch opening, first damage and commander loss.

Run python -B tests/check_outcome_probe.py PC.log x64.log [--report new.json].
Exit 0 requires all recorded fields to match and both events to be observed.
Exit 1 indicates a difference, 2 missing or incompatible evidence.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import sys

import check_opening_probe as opening
from check_opening_probe import require, uint

START = {0: "uul0001", 1: "uul0002", 2: "uul0002"}
WIDTH = {"U": 11, "E": 10, "T": 2, "DONE": 3}


def markers(text):
    for line, raw in enumerate(text.splitlines(), 1):
        match = re.search(r"(?<!\S)SC2LIFE(?:\s|$)", raw)
        if match:
            row = raw[match.end():].split()
            require(row and len(row) == WIDTH.get(row[0]), f"Malformed outcome row at line {line}")
            yield row


def numbers(items):
    require(all(re.fullmatch(r"-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?", value)
                and math.isfinite(float(value)) for value in items), "Invalid outcome number")


def parse(text):
    stream = iter(markers(text))
    units, economies, contact = {}, {}, None
    survivors = set(START)
    for tick in range(609, 12009, 9):
        for side in (1, 2):
            full = side == 1 or (tick-609) % 90 == 0
            row = next(stream, None)
            seen = set()
            complete = 0
            while row and row[0] == "U":
                uid = uint(row[3])
                require(full and (uint(row[1]), uint(row[2])) == (tick, side)
                        and uid not in seen, f"Unexpected or duplicate unit at {tick}")
                bp = row[4]
                require(re.fullmatch(r"[A-Za-z0-9_]+", bp), "Bad unit type")
                numbers(row[5:])
                hp, maximum, fraction = map(float, row[8:11])
                require(maximum > 0 and 0 <= fraction <= 1, "Invalid health or completion")
                if side == 1:
                    require(uid in survivors and START.get(uid) == bp, "Starting army changed")
                    if hp < maximum and contact is None:
                        contact = dict(tick=tick, unit=uid, blueprint=bp, hp=row[8], max_hp=row[9])
                seen.add(uid)
                complete += fraction == 1
                units[tick, side, uid] = row[4:]
                row = next(stream, None)
            require(row and row[0] == "E" and (uint(row[1]), uint(row[2])) == (tick, side),
                    f"Missing army {side} at tick {tick}")
            counts = uint(row[3]), uint(row[4])
            require(counts[0] >= counts[1] and (not full or counts == (len(seen), complete)),
                    f"Invalid army totals at {tick}")
            numbers(row[5:])
            economies[tick, side] = row[3:]
            if side == 1:
                require(tick != 609 or seen == set(START), "Missing starting units")
                survivors = seen
        require(next(stream, None) == ["T", str(tick)], f"Missing sample at {tick}")
        if 0 not in survivors or tick >= 12000:
            end = "loss" if 0 not in survivors else "limit"
            require(next(stream, None) == ["DONE", str(tick), end] and next(stream, None) is None,
                    "Missing or inconsistent outcome terminator")
            return dict(units=units, economies=economies, contact=contact, end=tick,
                        loss_tick=tick if end == "loss" else None)
    raise ValueError("Missing outcome")


def difference(a, b):
    keys = sorted(set(a) | set(b))
    different = [k for k in keys if a.get(k) != b.get(k)]
    first = None
    if different:
        k = different[0]
        first = dict(key=k, pc=a.get(k), x64=b.get(k))
    return dict(count=len(keys), different=len(different), first=first)


def compare(pc, x64):
    initial = opening.compare(pc, x64)
    require(initial["status"] != "incompatible", "Different launch settings")
    settings = initial["configuration"]
    seats = settings["seats"]
    require(settings["scene"]["map"] == "/maps/sc2_mp_001/sc2_mp_001.scmap"
            and settings["scene"]["victory"] == "demoralization"
            and settings["seed"] == 73531 and seats[1]["human"] and seats[1]["faction"] == 1
            and seats[2]["faction"] == 2 and seats[2]["personality"] == "Normal",
            "Unexpected reference scenario")
    a, b = parse(pc), parse(x64)
    result = {"opening": initial["status"], "configuration": settings}
    for key in ("contact", "loss_tick"):
        result[key] = dict(pc=a[key], x64=b[key], match=a[key] is not None and a[key] == b[key])
    for key in ("units", "economies"):
        result[key] = difference(a[key], b[key])
    result["status"] = "match" if (initial["status"] == "match" and result["contact"]["match"]
                                    and result["loss_tick"]["match"] and not result["units"]["different"]
                                    and not result["economies"]["different"]) else "different"
    return result


def run_report(comparator, description, argv=None):
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("pc", type=Path)
    parser.add_argument("x64", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args(argv)
    try:
        a, b = args.pc.read_bytes(), args.x64.read_bytes()
        require(a != b, "Need separate original and x64 recordings")
        report = comparator(a.decode("utf-8-sig", "replace"), b.decode("utf-8-sig", "replace"))
        report["sha256"] = dict(pc=hashlib.sha256(a).hexdigest(), x64=hashlib.sha256(b).hexdigest())
        data = json.dumps(report, indent=2, sort_keys=True)
        if args.report:
            with args.report.open("x", encoding="utf-8") as output:
                output.write(data + "\n")
            print(report["status"], args.report)
        else:
            print(data)
        return 0 if report["status"] == "match" else 1
    except (OSError, ValueError) as exc:
        print(str(exc), file=sys.stderr)
        return 2


def main(argv=None):
    return run_report(compare, __doc__, argv)


if __name__ == "__main__":
    sys.exit(main())
