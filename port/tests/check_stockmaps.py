"""Exercise the local window on the supplied skirmish catalog.

The default covers every shipped map. Pass one or more IDs to repeat a
subset. The UI checks send events only to the hidden test window.
"""
import argparse
import ctypes
from pathlib import Path
import re
import subprocess
import tempfile

from check_stockframe import BUILD, DATA, bundle, run_packages, stage
from stock_research_pages import PAGES, research_groups


FACTIONS = {
    "uef": ("uub0702", 8, 24),
    "cybran": ("ucb0702", 8, 23),
    "illuminate": ("uib0702", 7, 26),
}


def catalog(root, *, game=False):
    if game:
        code, report = run_packages(root, "stocksetup", [], 600)
        if code:
            raise RuntimeError(f"Stock setup failed ({code})\n{report}")
    else:
        run = subprocess.run([BUILD / "port64_stocksetup.exe"], cwd=root, capture_output=True,
                             check=True, timeout=90)
        report = run.stdout.decode("utf-8", "replace")
    maps = {}
    for row in report.splitlines():
        if row.startswith("map "):
            _, name, x, z, starts, _ = row.split(" ", 5)
            maps[name] = (int(x), int(z), int(starts))
    if len(maps) != 26:
        raise SystemExit(f"Expected 26 stock maps, got {len(maps)}")
    return maps


def run_player(root, args, *, game=False):
    if game:
        return run_packages(root, "stockplay", args, 1800)
    run = subprocess.run([BUILD / "port64_stockplay.exe", DATA, root / "effects.scd", *args],
                         cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=180)
    return run.returncode, run.stdout.decode("utf-8", "replace")


def validate(root, *, game=False):
    for args, message in (
        (["--map", "../test"], "Unknown skirmish map"),
        (["--map", "SC2_MP_201", "--start", "3"], "distinct starting slots"),
        (["--enemy-start", "1"], "distinct starting slots"),
        (["--faction", "invalid"], "Expected uef, cybran or illuminate"),
    ):
        code, report = run_player(root, ["--inspect", *args], game=game)
        if not code or message not in report or "launch " in report:
            raise SystemExit(f"Invalid configuration was not rejected early {args}\n{report}")


def inspect(root, folder, name, size, i, all_ai, crossing=False, *, game=False, paired=False):
    w, h, slots = size
    sides = list(FACTIONS)
    side_index = i if paired else i + 1
    side, other = sides[side_index % 3], sides[(side_index + 1) % 3]
    generator, builds, land = FACTIONS[side]
    ai = paired or all_ai or i % 2
    first, second = (1, 2)
    if i % 4 == 1 and not crossing and not paired:
        first, second = slots, 1
    label = name + ("-crossing" if crossing else "")
    image = folder / f"{label}.png"
    args = ["--inspect-ai" if ai else "--inspect", "--map", name, "--faction", side,
            "--opponent", other, "--start", str(first), "--enemy-start", str(second),
            "--image", image]
    code, report = run_player(root, args, game=game)
    log = folder / f"{label}.txt"
    log.write_text(report.replace("\r", ""), encoding="utf-8")
    checks = [
        f"Skirmish {name} {w} x {h} {slots} slots",
        f"Start 1 ARMY_{first} faction {sides.index(side) + 1} ",
        f"Start 2 ARMY_{second} faction {sides.index(other) + 1} ",
        f"Map player {name} {generator} builds {builds} land {land} tabs 5 icons 3 tick 30",
        "additional permutations 0",
        "finished 30 callback_errors 0 fatal 0",
    ]
    if ai:
        checks.append("AI active 1 ")
    if ai and name == "sc2_mp_103":
        # The evaluator tests the route between opposing starts. On
        # Weddell Isles, 4 and 1 share an island while 1 and 2 do not.
        route = int((first, second) == (4, 1))
        checks.append(f"AI active 1 land {route} amphibious {route}")
    bounds = re.search(r"Playable (\d+) (\d+) (\d+) (\d+)", report)
    if code or any(label not in report for label in checks) or bounds is None:
        raise RuntimeError(f"Failed {name} ({code}), see {log}")
    x0, z0, x1, z1 = map(int, bounds.groups())
    if not (0 <= x0 < x1 <= w and 0 <= z0 < z1 <= h):
        raise RuntimeError(f"Invalid playable bounds in {log}")
    if name == "sc2_mp_002" and (x0, z0, x1, z1) != (172, 156, 852, 868):
        raise RuntimeError("Open Palms bounds")
    research_groups(report, side)
    seen = set()
    for capture in (image, Path(f"{image}.cost.png"), Path(f"{image}.research.png"),
                    *(Path(f"{image}.research-{tab}.png") for tab in PAGES)):
        data = capture.read_bytes()
        header = data[:24]
        if header[:8] != b"\x89PNG\r\n\x1a\n" or header[16:24] != bytes.fromhex("00000500000002d0"):
            raise RuntimeError(f"Invalid capture {capture}")
        if data in seen:
            raise RuntimeError(f"Repeated map view {capture}")
        seen.add(data)
    print(name, side, first, "vs", other, second, "AI" if ai else "idle", bounds[0], flush=True)


def check(root, ids, all_ai=False, *, game=False, paired=False):
    if not game:
        stage(root)
        bundle(root, False)
    available = catalog(root, game=game)
    unknown = set(ids) - set(available)
    if unknown:
        raise SystemExit("Unknown maps " + ", ".join(sorted(unknown)))
    folder = BUILD / ("stockmaps-paired" if paired else "stockmaps")
    folder.mkdir(exist_ok=True)
    validate(root, game=game)
    failed = []
    runs = 0
    for i, name in enumerate(sorted(available)):
        if ids and name not in ids:
            continue
        try:
            inspect(root, folder, name, available[name], i, all_ai, game=game, paired=paired)
            runs += 1
            if name == "sc2_mp_103" and not paired:
                inspect(root, folder, name, available[name], i, True, crossing=True, game=game)
                runs += 1
        except (RuntimeError, ValueError, subprocess.TimeoutExpired, OSError) as exc:
            print(exc, flush=True)
            failed.append(name)
    if failed:
        raise SystemExit("Map failures " + ", ".join(failed))
    print(f"Verified {runs} starts on {len(set(ids)) or len(available)} maps with player, cost and research captures")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("maps", nargs="*", type=str.lower, help="map IDs, e.g. SC2_MP_001")
    parser.add_argument("--ai", action="store_true", help="run the Normal AI on every map")
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    parser.add_argument("--paired", action="store_true", help="use PC reference seats 1 and 2 with Normal AI")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="map-play-", dir=BUILD) as work:
        check(Path(work), args.maps, args.ai, game=args.game, paired=args.paired)
