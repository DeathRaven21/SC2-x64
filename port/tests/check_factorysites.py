"""Compare fresh scripted factory sites on verified stock heightfields and path grids.

Requires rulesdata and freshproduction binaries. Scenario scripts and start markers
are not loaded. Only the terrain samples, water level and path data come from maps.
"""
import argparse
import struct
import subprocess

from check_freshproduction import BUILD, candidates, gather, pair_input, production_suite, trace_ticks
from check_mapcosts import checked, checked_data, inputs


DRY = ("sc2_mp_004", "sc2_mp_005", "sc2_mp_006")
WET = ("sc2_mp_001", "sc2_mp_003", "sc2_mp_201")
LAND_ORDERS = (("uub0001", "uul0103"), ("uib0001", "uil0101"), ("uub0002", "uua0101"))
SEA_ORDERS = (("uub0003", "uus0102"), ("uub0003", "uus0104"), ("uub0003", "uul0002"))


def stock_maps():
    remaining = set(DRY + WET)
    for archive, name, costs, field, info in inputs():
        if archive.lower() != "maps.scd":
            continue
        label = name.split("/")[1]
        if label not in remaining:
            continue
        payload, _, _, _, wet = checked(costs, field, info)
        w, h, water, _ = struct.unpack("<IIIf", payload[0])
        if w != h or w != (1024 if wet else 512) or wet != (label in WET) or bool(water) != wet:
            raise ValueError(f"Unexpected stock terrain for {label}")
        yield label, payload, wet
        remaining.remove(label)
        if not remaining:
            return
    raise ValueError(f"Missing stock maps {sorted(remaining)}")


def site(payload, wet):
    params, packed, _, costs = payload
    w, h, _, surface = struct.unpack("<IIIf", params)
    heights = memoryview(packed).cast("H")
    _, raw = checked_data(costs)
    _, _, start = struct.unpack_from("<III", raw)
    grids = [struct.unpack_from("<5I", raw, start + layer * 28)
             for layer in ((0, 4) if wet else (0, 1))]

    def open_ground(x, z):
        # Keep the factory and the corridor to each rally point in one
        # passable region of every relevant layer. Include all four
        # height samples of each cell when testing flatness or depth.
        x0, x1, z0, z1 = x - 10, x + 11, z - 10, z + 23
        span = x1 - x0
        for _, _, cost, _, region in grids:
            tile = raw[region + z*w + x]
            if tile == 255:
                return False
            for v in range(z0, z1):
                strip = v * w + x0
                if (raw[cost+strip:cost+strip+span] != b"\x01" * span or
                        raw[region+strip:region+strip+span] != bytes([tile]) * span):
                    return False
        sample = heights[z*(w+1)+x]
        for v in range(z0, z1+1):
            row = heights[v*(w+1)+x0:v*(w+1)+x1+1]
            if wet:
                if max(row) > 128 * (surface - 6):
                    return False
            elif max(row) != sample or min(row) != sample:
                return False
        return True

    points = ((x, z) for z in range(32, h-32, 8) for x in range(32, w-32, 8))
    for x, z in sorted(points, key=lambda p: (p[0]-w//2)**2 + (p[1]-h//2)**2):
        if open_ground(x, z):
            return x, z
    raise ValueError("No suitable factory site")


def run(prefix, packet, via_user=False, via_world=False):
    suite = production_suite(via_user, via_world)
    exe = BUILD / f"{prefix}_{suite}.exe"
    result = subprocess.run([exe, "--map"], input=packet, cwd=BUILD, stdout=subprocess.PIPE,
                            check=True, timeout=120, creationflags=subprocess.CREATE_NO_WINDOW)
    return result.stdout.splitlines(keepends=True)


def exercise(orders, label, terrain, wet, via_user=False, via_world=False):
    x, z = site(terrain, wet)
    pairs = SEA_ORDERS if wet else LAND_ORDERS
    packet = (struct.pack("<3I", len(pairs), x, z) + b"".join(terrain)
              + b"".join(pair_input(*orders[pair]) for pair in pairs))
    original = run("orig32", packet, via_user, via_world)
    native = run("port64", packet, via_user, via_world)
    ticks = 0
    for pair, a, b in zip(pairs, original, native, strict=True):
        if a != b:
            raise AssertionError(f"{label} production mismatch at {pair}")
        ticks += trace_ticks(a, f"{label} {pair}", via_world)
    print(f"{label} ({x}, {z}) matched {len(pairs)} orders, {ticks:,} ticks")
    return len(pairs), ticks, sum(map(len, original))


def main(overlay, via_user=False, via_world=False):
    orders = {(row[0], row[2]): row for row in candidates(gather(overlay))}
    totals = [exercise(orders, *entry, via_user=via_user, via_world=via_world)
              for entry in stock_maps()]
    count, ticks, size = map(sum, zip(*totals))
    print(f"{overlay} matched {count} orders over {len(totals)} stock terrains, "
          f"{ticks:,} ticks, {size:,} bytes")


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
