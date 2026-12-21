"""Compare supplied orders through fresh sessions. Build rulesdata and freshproduction first."""
import argparse
import struct
import subprocess

from blueprint_data import BUILD, pack_record
from check_factoryproduction import WATER, gather, scenario


def fields(source, names):
    return {k: source[k] for k in names.split() if k in source}


def extract(source, factory):
    # Retain the catalog's category expressions and all economic, footprint,
    # navigation and movement inputs needed to build and move the product.
    # The isolated pair has no external upgrades, scripts, weapons or visuals.
    result = fields(source, "BlueprintId Source Categories SizeX SizeY SizeZ Footprint "
                    "AverageDensity FallingDensity InertiaTensorX InertiaTensorY InertiaTensorZ "
                    "CollisionOffsetX CollisionOffsetY CollisionOffsetZ")
    result["ScriptModule"] = "/class.lua"
    result["General"] = fields(source["General"], "BuildIconIndex BuildIconPage "
                               "BuildIconSortPriority CommandCaps UseInitialRally CapCost")
    result["Defense"] = fields(source["Defense"], "Health MaxHealth")
    result["Economy"] = fields(source["Economy"], "BuildRate BuildTime EnergyValue MassValue "
                               "BuildTimeMultiplier BuildMassCostMultiplier BuildEnergyCostMultiplier "
                               "InitialRallyX InitialRallyZ")
    if factory:
        result["Economy"]["BuildableCategory"] = source["Economy"]["BuildableCategory"]
        result["Build"] = fields(source.get("Build", {}), "BuildModifiersExclusionCategory "
                                 "FinishBuildAnimDelay FinishBuildRolloffDelay")
    result["Physics"] = fields(source["Physics"], "MotionType AltMotionType BuildOnLayerCaps "
                               "MaxAcceleration MaxSpeed MaxBrake TurnRate TurnRadius TurnFacingRate "
                               "MaxSpeedReverse MaxSteerForce RotateOnSpot RotateOnSpotThreshold "
                               "CollisionPushClass CollisionPushable CollisionSoftResolve "
                               "BackUpDistance BankingSlope CatchUpAcc DiveSurfaceSpeed Elevation "
                               "LayerChangeOffsetHeight LayerTransitionDuration RollDamping "
                               "RollStability WobbleFactor WobbleSpeed RotateBodyWhileMoving")
    if source["Physics"].get("MotionType") == "RULEUMT_Air":
        result["Air"] = fields(source["Air"], "CanFly Winged BankForward MaxAirspeed MinAirspeed "
                               "TurnSpeed StartTurnDistance BankFactor LiftFactor CombatTurnSpeed "
                               "TightTurnMultiplier TransportHoverHeight KMove KMoveDamping "
                               "KLift KLiftDamping KTurn KTurnDamping KRoll KRollDamping")
        result["Physics"].update(fields(source["Physics"], "GroundCollisionOffset"))
    result["Navigation"] = fields(source.get("Navigation", {}), "Radius MaxRepulseForce "
                                  "RepulseRange PathGoalRadius GroundFriction IgnoreNeighbors "
                                  "FootprintSizeX FootprintSizeZ")
    return result


def pair_input(builder, factory, product, unit, excluded):
    _, _, energy, mass, e_scale, m_scale, _, _, x, z, *_ = scenario(factory, unit, excluded)
    if not excluded:
        energy *= e_scale
        mass *= m_scale
    caps = factory["Physics"]["BuildOnLayerCaps"]
    layers = [n for k, n in (("Land", 1), ("Water", 8), ("Air", 16)) if caps.get("LAYER_" + k)]
    if len(layers) != 1:
        raise AssertionError(f"Ambiguous factory layer {builder}")
    layer, = layers
    height = {1: 0, 8: 9, 16: factory["Physics"].get("Elevation", 0)}[layer]
    air = unit["Physics"]["MotionType"] == "RULEUMT_Air"
    mobile = factory["Physics"].get("MaxSpeed", 0) > 0
    return (struct.pack("<5f3I", x, z, energy, mass, height, layer, air, mobile)
            + pack_record(builder, "UnitBlueprint", extract(factory, True))
            + pack_record(product, "UnitBlueprint", extract(unit, False)))


def candidates(catalog):
    for builder, factory, buildable, excluded in catalog.values():
        if "FACTORY" not in factory.get("Categories", {}).values():
            continue
        for ordinal in sorted(buildable):
            if ordinal in catalog:
                product, unit, _, _ = catalog[ordinal]
                motion = unit.get("Physics", {}).get("MotionType")
                if motion in ("RULEUMT_Land", "RULEUMT_Air") or motion in WATER:
                    yield builder, factory, product, unit, ordinal in excluded


def production_suite(via_user, via_world):
    if via_world:
        return "worldplay"
    return "userproduction" if via_user else "freshproduction"


def trace_ticks(line, label, via_world):
    values = line.split(b"[", 1)[0].split()
    # Two initial IDs, then one block of twenty words per simulation beat.
    # A second player order contributes three words between two blocks.
    if via_world:
        clicks = [i for i in range(22, len(values) - 22, 20) if values[i] == b"c11c"]
        if len(clicks) != 1 or values[clicks[0] + 2] not in (b"2", b"4"):
            raise AssertionError(f"Missing move click in {label}")
        del values[clicks[0]:clicks[0] + 3]
    if len(values) < 22 or (len(values) - 2) % 20:
        raise AssertionError(f"Incomplete trace in {label}")
    return (len(values) - 2) // 20


def run(prefix, data, via_user=False, via_world=False):
    suite = production_suite(via_user, via_world)
    exe = BUILD / f"{prefix}_{suite}.exe"
    result = subprocess.run([exe, "--input"], cwd=BUILD, input=data, stdout=subprocess.PIPE,
                            timeout=120, check=True, creationflags=subprocess.CREATE_NO_WINDOW)
    return result.stdout.splitlines(keepends=True)


def main(overlay, via_user=False, via_world=False):
    rows = list(candidates(gather(overlay)))
    if not rows:
        raise ValueError("No eligible factory orders")
    payload = struct.pack("<I", len(rows)) + b"".join(pair_input(*row) for row in rows)
    orig = run("orig32", payload, via_user, via_world)
    port = run("port64", payload, via_user, via_world)
    ticks = 0
    for (builder, _, product, _, _), first, second in zip(rows, orig, port, strict=True):
        if first != second:
            raise AssertionError(f"Fresh production mismatch at {builder} producing {product}")
        ticks += trace_ticks(first, f"{builder} producing {product}", via_world)
    carriers = sum(f["Physics"].get("MaxSpeed", 0) > 0 for _, f, *_ in rows)
    print(f"{overlay} matched {len(rows)} factory orders ({carriers} mobile) from fresh games, "
          f"{ticks:,} ticks, {sum(map(len, orig)):,} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--overlay", choices=("base", "dlc1", "campaign", "all"), default="base")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--via-user", action="store_true",
                      help="Issue the build order from the player Lua state")
    mode.add_argument("--via-world", action="store_true",
                      help="Select the released product in Lua and click a second destination")
    args = parser.parse_args()
    main(args.overlay, args.via_user, args.via_world)
