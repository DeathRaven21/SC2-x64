"""Compare complete two-army SC2PAIR opening logs. No game files are needed.

Run python -B tests/check_opening_probe.py PC.log x64.log [--report new.json].
Exit code 0 requires an exact match, 1 indicates field differences, 2 denotes
invalid or incompatible inputs and 3 is a cadence measurement (never a pass).
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys


SCENE = ("map", "victory", "team_lock", "fog", "unit_cap", "prebuilt_units")
SEAT = ("army", "faction", "team", "color", "human", "personality")
ECONOMY = ("mass", "energy", "research", "mass_income", "energy_income")
UNIT = ("blueprint", "x", "y", "z", "hp", "max_hp", "progress", "state")
GROUPS = {"positions": ("x", "y", "z"), "health": ("hp", "max_hp"),
          "progress": ("progress",), "unit_state": ("state",)}
CATEGORIES = ("economy", "roster", *GROUPS)
WIDTH = {"SEED": 2, "S": 8, "SCENE": 7, "U": 12, "E": 9, "T": 2, "END": 2}
TICKS = [*range(1, 91), *range(99, 1009, 9)]


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def markers(text):
    # Game logs include unrelated messages and prefixes such as "info: ".
    for line, raw in enumerate(text.splitlines(), 1):
        match = re.search(r"(?<!\S)SC2PAIR(?:\s|$)", raw)
        if not match:
            continue
        row = raw[match.end():].split()
        # An actual blank personality is printed as a trailing separator.
        if len(row) == 7 and row[0] == "S" and row[-1] == "true" and raw[-1].isspace():
            row.append("")
        require(row and len(row) == WIDTH.get(row[0]) and "\ufffd" not in raw[match.end():],
                f"Line {line}: malformed or unknown marker")
        yield line, row


def uint(value):
    require(re.fullmatch(r"[0-9]{1,10}", value) and int(value) <= 0xffffffff,
            "Expected an unsigned 32-bit integer")
    return int(value)


def numbers(values):
    # Keep all six printed places and the sign. Never round to a looser tolerance.
    require(all(re.fullmatch(r"-?[0-9]+\.[0-9]{6}", x) for x in values),
            "Expected a finite value printed to six decimal places")


def cadence(ticks, measure):
    require(ticks and ticks[-1] >= 1000 and ticks[0] < 90, "Incomplete opening")
    require(ticks == TICKS or measure,
            "Unexpected sample cadence. Use --measure-cadence for diagnostics only")
    steps = list(zip(ticks, ticks[1:]))
    short = {b-a for a, b in steps if a < 90}
    long = {b-a for a, b in steps if a >= 90}
    require(len(short) == len(long) == 1, "Inconsistent cadence or missing samples")
    early, late = short.pop(), long.pop()
    require(ticks[0] <= early, "Missing the start of the opening")
    return dict(first=ticks[0], last=ticks[-1], count=len(ticks), early_step=early, late_step=late)


def reader(stream):
    def take(*kinds):
        line, row = next(stream, (None, None))
        require(row is not None, "Truncated opening, expected " + "/".join(kinds))
        require(row[0] in kinds, f"Line {line}: expected {'/'.join(kinds)}, found {row[0]}")
        return row
    return take


def sample(take, row, tick):
    armies, seen = {}, set()
    for side in (1, 2):
        if side == 2:
            row = take("U")
        units = {}
        while row[0] == "U":
            require((uint(row[1]), uint(row[2])) == (tick, side), "Unit outside its sample")
            uid = uint(row[3])
            require(uid not in seen, f"Duplicate unit {uid} at tick {tick}")
            seen.add(uid)
            require(re.fullmatch(r"[a-zA-Z0-9_]+", row[4]) and row[4].lower() != "nil",
                    "Missing blueprint")
            numbers(row[5:11])
            # Both Building and Busy produce 'Bu'. Retain the literal label.
            require(re.fullmatch(r"\.|(?:Mo)?(?:Bu)?(?:At)?(?:Up)?(?:Re)?(?:Gu)?(?:Pa)?(?:Bu)?", row[11]),
                    "Invalid state flags")
            units[uid] = dict(zip(UNIT, row[4:]))
            row = take("U", "E")
        require((uint(row[1]), uint(row[2])) == (tick, side), "Economy outside its sample")
        require(uint(row[3]) == len(units), f"Live count differs at tick {tick} side {side}")
        numbers(row[4:])
        armies[side] = (dict(zip(ECONOMY, row[4:])), units)
    require(uint(take("T")[1]) == tick, "Wrong tick terminator")
    return armies


def snapshot(text):
    # The separate motion task records the tracker tick between 603 and 612.
    # Its pose and bone diagnostics have their own schema.
    rows = []
    for raw in text.splitlines():
        hit = re.search(r"(?<!\S)SC2MOTION\s+([UET]\s+.*)$", raw)
        if hit:
            # High-frequency poses end with "T tick live_count".
            end = re.fullmatch(r"T ([0-9]+) [0-9]+", hit[1])
            if end and uint(end[1]) != 609:
                continue
            rows.append("SC2PAIR " + hit[1])
    if not rows:
        return None
    stream = iter(markers("\n".join(rows)))
    take = reader(stream)
    result = sample(take, take("U"), 609)
    require(next(stream, None) is None, "Duplicate tick 609")
    return result


def parse(text, measure=False):
    stream = iter(markers(text))
    take = reader(stream)
    config = {"seed": uint(take("SEED")[1])}
    seats = {}
    for side in (1, 2):
        row = take("S")
        require(uint(row[1]) == side, "Repeated or missing seat")
        seat = dict(zip(SEAT, row[2:]))
        require(re.fullmatch(r"ARMY_[0-9]+", seat["army"]), "Missing army name")
        for key in ("faction", "team", "color"):
            seat[key] = uint(seat[key])
        require(seat["faction"] in (1, 2, 3), "Missing or unknown faction")
        require(seat["human"] in ("true", "false"), "Invalid human flag")
        seat["human"] = seat["human"] == "true"
        require(seat["human"] or seat["personality"].lower() not in ("", "-", "nil"),
                "Missing AI personality")
        seats[side] = seat
    require(seats[1]["human"] != seats[2]["human"], "Expected one human and one AI")
    require(seats[1]["army"] != seats[2]["army"], "Duplicate army name")
    config["seats"] = seats
    scene = dict(zip(SCENE, take("SCENE")[1:]))
    require(scene["map"].startswith("/maps/") and scene["map"].endswith(".scmap"), "Missing map")
    require(all(scene[k] not in ("-", "nil") for k in SCENE if k != "team_lock"),
            "Missing scene option")
    config["scene"] = scene
    samples = {}
    last = -1
    while True:
        row = take("U", "END")
        tick = uint(row[1])
        if row[0] == "END":
            require(tick == last and next(stream, None) is None, "Invalid or repeated END marker")
            break
        require(last < tick and last < 1000, "Repeated, reversed or extra tick")
        samples[tick] = sample(take, row, tick)
        last = tick
    return config, samples, cadence(list(samples), measure)


def configuration_differences(pc, x64, prefix=""):
    for name, value in pc.items():
        field = f"{prefix}{name}"
        if isinstance(value, dict):
            yield from configuration_differences(value, x64[name], field + ".")
        elif value != x64[name]:
            yield dict(field=field, pc=value, x64=x64[name])


def differences(pc, x64):
    """First difference per field group in one army, aligned by observed ID."""
    left, a = pc
    right, b = x64
    result = {}
    for field in ECONOMY:
        if left[field] != right[field]:
            result["economy"] = dict(field=field, pc=left[field], x64=right[field])
            break
    for uid in sorted(a.keys() | b.keys()):
        p, x = a.get(uid), b.get(uid)
        bp = p["blueprint"] if p else None
        bx = x["blueprint"] if x else None
        if bp != bx:
            result.setdefault("roster", dict(unit=uid, field="blueprint", pc=bp, x64=bx,
                                             pc_live=len(a), x64_live=len(b)))
        if not p or not x:
            continue
        for category, names in GROUPS.items():
            for field in names:
                if p[field] != x[field] and category not in result:
                    result[category] = dict(unit=uid, field=field, pc=p[field], x64=x[field],
                                            pc_blueprint=bp, x64_blueprint=bx)
    return result


def summarize(p, x, ticks, side):
    result = {key: dict(matched=0, different=0, unpaired=0, first=None) for key in CATEGORIES}
    complete = set()
    for tick in ticks:
        diff = differences(p[tick][side], x[tick][side])
        if not diff:
            complete.add(tick)
        for key, row in result.items():
            if key in diff:
                row["different"] += 1
                if row["first"] is None:
                    row["first"] = dict(tick=tick, **diff[key])
            elif key in GROUPS and "roster" in diff:
                # Matching just the surviving overlap is not a complete tick.
                row["unpaired"] += 1
            else:
                row["matched"] += 1
    return dict(seat=side, matched_ticks=len(complete), categories=result), complete


def compare(pc_text, x64_text, measure=False):
    pc, p, ref = parse(pc_text, measure)
    x64, x, candidate = parse(x64_text, measure)
    issues = list(configuration_differences(pc, x64))
    if issues:
        return dict(status="incompatible", configuration_differences=issues)
    ticks = sorted(p.keys() & x.keys())
    cadence_info = dict(pc=ref, x64=candidate, pc_only=sorted(p.keys()-x.keys()),
                        x64_only=sorted(x.keys()-p.keys()))
    report = dict(configuration=pc, cadence=cadence_info, compared_ticks=len(ticks))
    complete = set(ticks)
    for side, seat in pc["seats"].items():
        role = "human" if seat["human"] else "ai"
        report[role], equal = summarize(p, x, ticks, side)
        complete.intersection_update(equal)
    report["matched_ticks"] = len(complete)
    report["first_different_tick"] = next((t for t in ticks if t not in complete), None)
    report["status"] = "match" if len(complete) == len(ticks) else "different"
    originals, candidate = snapshot(pc_text), snapshot(x64_text)
    if originals is not None or candidate is not None:
        require(originals is not None and candidate is not None, "Missing companion tick 609")
        report["tick_609"] = {}
        for side, seat in pc["seats"].items():
            role = "human" if seat["human"] else "ai"
            diff = differences(originals[side], candidate[side])
            report["tick_609"][role] = {
                "pc_count": len(originals[side][1]), "x64_count": len(candidate[side][1]),
                "pc_economy": originals[side][0], "x64_economy": candidate[side][0],
                "roster_equal": "roster" not in diff, "economy_equal": "economy" not in diff,
                "differences": diff,
            }
            if diff:
                report["status"] = "different"
    if measure:
        report["status"] = "measurement"
    return report


def check(pc, x64, measure=False):
    original, native = pc.read_bytes(), x64.read_bytes()
    require(original != native, "Two distinct sources of evidence are required")
    # An unrelated game message may use a localized legacy encoding. Marker
    # payloads must still be intact. Never include unrelated lines in reports.
    report = compare(original.decode("utf-8-sig", "replace"), native.decode("utf-8-sig", "replace"), measure)
    report["sha256"] = dict(pc=hashlib.sha256(original).hexdigest(),
                            x64=hashlib.sha256(native).hexdigest())
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pc", type=Path)
    parser.add_argument("x64", type=Path)
    parser.add_argument("--report", type=Path, help="Write a new JSON file instead of printing it")
    parser.add_argument("--measure-cadence", action="store_true",
                        help="Measure shared ticks from different regular schedules. Always exits nonzero.")
    args = parser.parse_args(argv)
    try:
        result = check(args.pc, args.x64, args.measure_cadence)
        data = json.dumps(result, sort_keys=True, indent=2)
        if args.report:
            with args.report.open("x", encoding="utf-8") as output:
                output.write(data + "\n")
            print(result["status"], args.report)
        else:
            print(data)
        return {"match": 0, "different": 1, "incompatible": 2, "measurement": 3}[result["status"]]
    except (ValueError, OSError) as exc:
        print(str(exc), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
