"""Compare paid production and released land, water or air units using supplied blueprint values.

Build rulesdata and factorymove (factoryair for --air) first. Run this file from engine/port.
Only the data reader touches game files. The two test programs execute
their own small fixture scripts and never evaluate supplied Lua or mods.
"""
import argparse
import struct
import subprocess
import tempfile

from check_rulesdata import BUILD, members, prepare, records, run


def gather(overlay='base'):
    with (tempfile.TemporaryFile(dir=BUILD) as payload,
          tempfile.TemporaryFile(dir=BUILD) as orig,
          tempfile.TemporaryFile(dir=BUILD) as port):
        groups = prepare(payload, overlay)
        units = {key.lower(): item for key, item in groups['Unit'].items()}
        run('orig32', payload, orig)
        run('port64', payload, port)
        catalog = {}
        for first, second in zip(records(orig), records(port), strict=True):
            if first != second:
                raise AssertionError('Catalog comparison failed')
            n, = struct.unpack_from('<I', first)
            if first[4:4+n] != b'RUnitBlueprint':
                continue
            m, = struct.unpack_from('<I', first, 4+n)
            key = first[8+n:8+n+m].decode('ascii').lower()
            ordinal, refs = struct.unpack_from('<II', first, 8+n+m)
            offset = 16+n+m+refs*4
            _, words = struct.unpack_from("<II", first, offset)
            catalog[ordinal] = (key, units[key], members(first, offset),
                                members(first, offset + 8 + 4*words))
        return catalog


def scenario(factory, unit, excluded):
    producer = factory["Economy"]
    output = unit["Economy"]
    build = factory.get("Build", {})
    physics = unit["Physics"]
    defense = unit["Defense"]
    nav = unit.get("Navigation", {})
    if not factory.get("General", {}).get("UseInitialRally", True):
        raise ValueError("Unexpected factory without rally")
    if not unit["General"]["CommandCaps"].get("RULEUCC_Move"):
        raise ValueError("Product missing move command")
    return (
        producer.get("BuildRate", 1), output["BuildTime"],
        output.get("EnergyValue", 0), output.get("MassValue", 0),
        producer.get("BuildEnergyCostMultiplier", 1),
        producer.get("BuildMassCostMultiplier", 1),
        producer.get("BuildTimeMultiplier", 1), excluded,
        producer.get("InitialRallyX", 0), producer.get("InitialRallyZ", 5),
        build.get("FinishBuildAnimDelay", 0), build.get("FinishBuildRolloffDelay", 0),
        physics.get("MaxAcceleration", 0), physics["MaxSpeed"],
        physics.get("MaxBrake", 0), physics.get("TurnRate", 0),
        physics.get("TurnRadius", 5), physics.get("TurnFacingRate", 0),
        physics.get("MaxSpeedReverse", -1), physics.get("MaxSteerForce", 0),
        physics.get("RotateOnSpot", True), physics.get("RotateOnSpotThreshold", .5),
        physics.get("CollisionPushClass", 2), physics.get("CollisionPushable", True),
        physics.get("CollisionSoftResolve", False), nav.get("Radius", -1),
        nav.get("MaxRepulseForce", -1), nav.get("RepulseRange", -1),
        nav.get("PathGoalRadius", -1), nav.get("GroundFriction", .5),
        nav.get("IgnoreNeighbors", False), defense.get("Health", 0), defense["MaxHealth"],
    )


WATER = {"RULEUMT_Water": 3, "RULEUMT_SurfacingSub": 5, "RULEUMT_Amphibious": 6,
         "RULEUMT_Hover": 7, "RULEUMT_AmphibiousFloating": 9}


def water_settings(physics):
    return (
        WATER[physics["MotionType"]], physics.get("BackUpDistance", -1),
        physics.get("BankingSlope", 0), physics.get("CatchUpAcc", 0),
        physics.get("DiveSurfaceSpeed", 1), physics.get("Elevation", 0),
        physics.get("LayerChangeOffsetHeight", -.1), physics.get("LayerTransitionDuration", 0),
        physics.get("RollDamping", .5), physics.get("RollStability", .2),
        physics.get("WobbleFactor", 0), physics.get("WobbleSpeed", 0),
        physics.get("RotateBodyWhileMoving", False),
    )


def air_settings(unit):
    values = unit.get("Air", {})
    physics = unit["Physics"]
    if unit.get("CollisionShape", "COLSHAPE_Box") != "COLSHAPE_Box":
        raise ValueError("Aircraft fixture expects a box collision shape")
    if "AIR" not in unit.get("Categories", {}).values():
        raise ValueError("Missing AIR category")
    return (
        values.get("Winged", False), values.get("BankForward", False),
        values.get("MaxAirspeed", 0), values.get("MinAirspeed", 0),
        values.get("TurnSpeed", 1), values.get("StartTurnDistance", 0),
        values.get("BankFactor", .5), values.get("LiftFactor", 5),
        values.get("CombatTurnSpeed", 1), values.get("TightTurnMultiplier", 1),
        values.get("TransportHoverHeight", 0),
        values.get("KMove", 1), values.get("KMoveDamping", 1),
        values.get("KLift", 1), values.get("KLiftDamping", 1),
        values.get("KTurn", 3), values.get("KTurnDamping", 3),
        values.get("KRoll", 3), values.get("KRollDamping", 3),
        physics.get("Elevation", 0), physics.get("GroundCollisionOffset", 0),
        physics.get("WobbleFactor", 0), physics.get("WobbleSpeed", 0),
        *(unit.get("Size" + axis, 1) for axis in "XYZ"),
        unit.get("AverageDensity", .49), unit.get("FallingDensity", .49),
        *(unit.get("InertiaTensor" + axis, 0) for axis in "XYZ"),
        *(unit.get("CollisionOffset" + axis, 0) for axis in "XYZ"),
    )


def main(overlay, water=False, air=False):
    catalog = gather(overlay)
    pairs = {}
    shoreline = {}
    for builder, factory, buildable, excluded in catalog.values():
        if "FACTORY" not in factory.get("Categories", {}).values():
            continue
        for ordinal in sorted(buildable):
            if ordinal not in catalog:
                continue
            product, unit, _, _ = catalog[ordinal]
            motion = unit.get("Physics", {}).get("MotionType")
            if air:
                if motion == "RULEUMT_Air":
                    pairs[builder, product] = (scenario(factory, unit, ordinal in excluded)
                                               + air_settings(unit))
            elif water and motion in WATER:
                pairs[builder, product] = (scenario(factory, unit, ordinal in excluded)
                                           + water_settings(unit["Physics"]))
                if WATER[motion] in (6, 7, 9):
                    shoreline[builder, product] = pairs[builder, product]
            elif not water and motion == "RULEUMT_Land":
                pairs[builder, product] = scenario(factory, unit, ordinal in excluded)
    if not pairs:
        raise ValueError("No supplied factory and product pairs")

    compare(overlay, "air" if air else "water" if water else "land", pairs)
    if shoreline:
        compare(overlay, "coast", shoreline)


def compare(overlay, kind, pairs):
    def bits(value):
        word, = struct.unpack("<I", struct.pack("<f", value))
        return f"{word:08x}"

    payload = f"{len(pairs)}\n" + "".join(" ".join(map(bits, row)) + "\n" for row in pairs.values())

    def run_moves(prefix):
        driver = "factoryair" if kind == "air" else "factorymove"
        exe = BUILD / f"{prefix}_{driver}.exe"
        mode = "--input" if kind in ("land", "air") else "--" + kind
        result = subprocess.run([exe, mode], cwd=BUILD, input=payload.encode("ascii"),
                                stdout=subprocess.PIPE, timeout=90, check=True,
                                creationflags=subprocess.CREATE_NO_WINDOW)
        return result.stdout.splitlines(keepends=True)

    orig = run_moves("orig32")
    port = run_moves("port64")
    for pair, first, second in zip(pairs, orig, port, strict=True):
        if first != second:
            raise ValueError(f"Production mismatch at {pair}")
    factories, products = map(set, zip(*pairs))
    print(f"{overlay} production matched {len(pairs)} factory and {kind} product pairs "
          f"({len(factories)} factories, {len(products)} units, {sum(map(len, orig)):,} bytes)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--overlay", choices=("base", "dlc1", "campaign", "all"), default="base")
    movement = parser.add_mutually_exclusive_group()
    movement.add_argument("--air", action="store_true", help="use aircraft and flight parameters")
    movement.add_argument("--water", action="store_true", help="use naval, hover and amphibious products")
    args = parser.parse_args()
    main(args.overlay, args.water, args.air)