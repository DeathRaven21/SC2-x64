"""Check Off Base with the stock campaign scripts and native input.

This native-only regression uses an isolated local profile and runs the supplied
scenario and UI scripts. It does not open a window or access a physical cursor.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def check(executable, full=False, *, camera=False):
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stockoffbase-", dir=executable.parent) as folder:
        root = Path(folder)
        (root / "data").mkdir()
        for name in ("bp.scd", "lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for name in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[name] = str(profile)
        env["PATH"] = str(BUILD) + os.pathsep + env["PATH"]
        args = [executable, GAME / "gamedata"]
        if camera:
            args.append("--camera")
        elif full:
            args.append("--full")
        result = subprocess.run(
            args, cwd=root, timeout=900,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=env)
        print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
        if result.returncode:
            raise SystemExit(f"Off Base exited with 0x{result.returncode & 0xffffffff:08x}")
        markers = (
            b"campaign viewport SC2_CA_U02 seed 73531",
            b"off base opening ", b"off base commander landed ",
            b"off base air factory and Mass 01 complete ",
            b"off base intercepted (9/9)", b"off base research UAU_GUNSHIP (1/1)",
            b"off base defenses (15/15)", b"off base second phase ",
            b"stockoffbase passed SC2_CA_U02",
        )
        if camera:
            expected = [
                b"Off Base pose 1 512 103.425278 537.157959 1239.04016 3.14159274 1.17262042",
                b"Off Base pose 460 399.914703 109.286629 590.823181 140 3.14159274 1.17262042",
            ]
            if [s for s in result.stdout.splitlines() if s.startswith(b"Off Base pose ")] != expected:
                raise SystemExit("The Off Base opening or restored camera differs from the PC recording")
            markers = (markers[0], markers[-1])
        elif full:
            markers += (
                b"off base armor factory ", b"off base SecondaryEconUnits (4/4)",
                b"off base claimed Mass 08 ",
                b"off base claimed Mass 09 ", b"off base Economic Opportunist ",
                b"off base group uul0101 ", b"off base P2_PrimaryObjectiveFactories (5/5)",
                b"off base extraction tick ", b"off base victory SC2_CA_U02 ",
                b"off base menu SC2_CA_U03 U03 1 U04 0", b"off base unlocked SC2_CA_U03",
            )
        for marker in markers:
            if marker not in result.stdout:
                raise RuntimeError(f"Missing Off Base output {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockoffbase.exe")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--camera", action="store_true", help="Compare both PC views at 1280 x 768")
    group.add_argument("--full", action="store_true", help="Play through all six objectives and victory")
    args = parser.parse_args()
    check(args.executable, args.full, camera=args.camera)
