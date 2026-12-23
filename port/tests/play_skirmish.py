"""Start the local x64 campaign and skirmish player. See README.md for controls."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from check_stockframe import BUILD, DATA, bundle, stage


def play(args):
    exe = BUILD / "port64_stockplay.exe"
    if not exe.is_file():
        raise FileNotFoundError("Build port64_stockplay.exe before starting a session")
    # Keep saves and settings outside the original game and separate
    # from the fixture-based preview. Tests use disposable directories.
    root = BUILD / ("play-game" if args.game else "play-preview")
    root.mkdir(exist_ok=True)
    inputs = ("bp.scd", "lua.old", "loc_US.scd", "models.scd", "data", "effects.scd")
    if not args.game and not all((root / name).exists() for name in inputs):
        with tempfile.TemporaryDirectory(prefix="play-", dir=BUILD) as folder:
            prepared = Path(folder)
            stage(prepared)
            bundle(prepared, False)
            for name in inputs:
                if not (root / name).exists():
                    (prepared / name).rename(root / name)
    mode = "--frontend" if args.frontend else "--lobby" if args.lobby else "--ai" if args.ai else "--play"
    command = [exe, "--game", DATA.parent, mode] if args.game else [exe, DATA, root / "effects.scd", mode]
    for key in ("map", "faction", "opponent", "start", "enemy_start"):
        value = getattr(args, key)
        if value is not None:
            command.extend(["--" + key.replace("_", "-"), str(value)])
    if args.frontend:
        command.extend(args.switches)
    if args.windowed:
        command.extend(["/windowed", *map(str, args.windowed)])
    env = os.environ.copy()
    if args.banks:
        env["SC2_PCM_BANKS"] = str(args.banks.resolve(strict=True))
    return subprocess.run(command, cwd=root, env=env).returncode


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--frontend", action="store_true", help="start the main menu for campaign, skirmish and replays")
    mode.add_argument("--lobby", action="store_true", help="select the map, armies, teams and settings in the PC lobby")
    mode.add_argument("--ai", action="store_true", help="play against the Normal AI")
    factions = ("uef", "cybran", "illuminate")
    parser.add_argument("--map", help="skirmish map ID, e.g. SC2_MP_002")
    parser.add_argument("--faction", choices=factions)
    parser.add_argument("--opponent", choices=factions)
    parser.add_argument("--start", type=int, help="player start number, default 1")
    parser.add_argument("--enemy-start", type=int, help="opponent start number, default 2")
    parser.add_argument("--banks", type=Path, help="directory of plain PCM16 FSB4 banks for local audio")
    parser.add_argument("--windowed", nargs=2, type=int, metavar=("WIDTH", "HEIGHT"),
                        help="use the PC windowed size option (minimum 1024 by 720)")
    parser.add_argument("switches", nargs="*", metavar="SWITCH",
                        help="PC switches after --frontend, e.g. /map SC2_MP_001 /playerlimit 2")
    args = parser.parse_args()
    if args.switches and (not args.frontend or not args.switches[0].startswith("/")):
        parser.error("Pass PC launch switches after --frontend")
    if args.banks and not args.banks.is_dir():
        parser.error("The PCM bank directory does not exist")
    if args.windowed and any(not 1 <= n <= 16384 for n in args.windowed):
        parser.error("Window dimensions must be between 1 and 16384")
    if (args.lobby or args.frontend) and any(
        getattr(args, key) is not None for key in ("map", "faction", "opponent", "start", "enemy_start")
    ):
        parser.error("Select the starting positions and factions in the lobby")
    raise SystemExit(play(args))
