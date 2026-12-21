"""Run land reclaim orders with supplied unit, builder and wreckage data."""
import argparse
import struct
import tempfile
from collections import Counter

from blueprint_data import BUILD, pack_record
from check_freshproduction import extract, fields
from check_freshreclaim import script
from check_rulesdata import prepare
from check_wreckage import compare, value


def unit_fields(source):
    result = extract(source, False)
    result["Economy"].update(fields(source["Economy"], "ReclaimRate MaxBuildDistance"))
    result["Defense"].update(fields(source["Defense"], "RegenRate"))
    result["Display"] = fields(source.get("Display", {}), "UniformScale MeshBlueprintWrecked")
    result["Wreckage"] = source.get("Wreckage", {})
    return result


def candidates(groups):
    units = groups["Unit"]
    props = {k.lower(): v for k, v in groups["Prop"].items()}
    builders = [name for name, bp in sorted(units.items())
                if bp.get("General", {}).get("CommandCaps", {}).get("RULEUCC_Reclaim")
                and bp.get("Economy", {}).get("BuildRate", 0) > 0
                and bp["Physics"]["MotionType"] != "RULEUMT_Air"]
    selected = 0
    for name, bp in sorted(units.items()):
        if ("RECLAIMABLE" not in bp.get("Categories", {}).values()
                or not bp.get("Physics", {}).get("BuildOnLayerCaps", {}).get("LAYER_Land")):
            continue
        wreck = bp["Wreckage"]["Blueprint"].lower()
        builder = builders[selected % len(builders)]
        if builder == name:
            builder = builders[(selected+1) % len(builders)]
        selected += 1
        yield name, bp, builder, units[builder], wreck, props[wreck]


def payload(row):
    name, target, builder, source, wreck, prop = row
    first = unit_fields(target)
    second = unit_fields(source)
    second["Economy"].update(fields(source["Economy"], "BuildableCategory"))
    debris = fields(prop, "BlueprintId Source Categories SizeX SizeY SizeZ Footprint Physics "
                          "Economy Defense CollisionOffsetX CollisionOffsetY CollisionOffsetZ")
    debris["ScriptModule"] = "/class.lua"
    debris["Display"] = fields(prop.get("Display", {}), "UniformScale")
    # Place the actors apart, accounting for each target's footprint.
    fp = target.get("Footprint", {})
    size = max(fp.get("SizeX", 1), fp.get("SizeZ", 1))
    distance = int(size) + 10
    return (struct.pack("<I", distance) + pack_record(name, "UnitBlueprint", first)
            + pack_record(builder, "UnitBlueprint", second)
            + pack_record(wreck, "PropBlueprint", debris))


def single(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def yield_balance(source, reclaimer, key, balance):
    # The simulation stores the progress and each installment at single precision.
    economy, wreck = source["Economy"], source["Wreckage"]
    total = single(economy.get(key + "Value", 0) * wreck.get(key + "Mult", 0))
    time = single(economy["BuildTime"] * wreck.get("ReclaimTimeMultiplier", 0))
    rate = reclaimer["Economy"].get("ReclaimRate", 1)
    step = single(1 / max(1, single(single(time / rate) * 10)))
    installment = single(step * total)
    health = source["Defense"]["Health"]
    fraction = min(1, single(single(health * wreck.get("HealthMult", 1)) / health))
    progress = single(1 + single(fraction - 1))
    while progress > 0:
        remaining = max(0, single(progress - step))
        if remaining >= progress:
            raise AssertionError("Reclaim made no progress")
        scale = single(single(progress - remaining) / step)
        balance = single(balance + single(scale * installment))
        progress = remaining
    return balance


def run(overlay, limit=None):
    with tempfile.TemporaryFile(dir=BUILD) as f:
        rows = list(candidates(prepare(f, overlay)))[:limit]
    if not rows:
        raise AssertionError("No land reclaim definitions")
    trace = compare(len(rows), "freshreclaim", script(), b"".join(map(payload, rows)))
    ticks = 0
    builders = Counter()
    for row, line in zip(rows, trace.splitlines()[-len(rows):], strict=True):
        name, source, builder, reclaimer, *_ = row
        raw, events = line.split(b" [setup:", 1)
        words = raw.split()
        last = words[-14:-1]
        if (len(words) % 13 != 1 or last[5] != b"0" or words[-1] != b"0"
                or last[10] != b"7" or b"uVOnReclaimed" not in events or b"rpd" not in events):
            raise AssertionError((name, builder, last, events[-196:]))
        for word, key, balance in ((last[6], "Energy", 500), (last[7], "Mass", 300)):
            expected = yield_balance(source, reclaimer, key, balance)
            if value(word) != expected:
                raise AssertionError((name, builder, key, value(word), expected))
        builders[builder] += 1
        ticks += len(words) // 13
    print(f"{overlay} matched {len(rows)} reclaim orders, {ticks:,} ticks, "
          f"{len(trace):,} bytes, {dict(builders)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--overlay", choices=("base", "dlc1", "campaign", "all"), default="base")
    parser.add_argument("--limit", type=int)
    args = parser.parse_args()
    run(args.overlay, args.limit)
