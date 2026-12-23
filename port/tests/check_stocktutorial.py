"""Check the PC tutorials with the stock campaign scripts and native input.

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


def check(executable, second=False):
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stocktutorial-", dir=executable.parent) as folder:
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
        if second:
            args.append("--second")
        result = subprocess.run(
            args, cwd=root, timeout=900,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=env)
        print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
        if result.returncode:
            raise SystemExit(f"Tutorial exited with 0x{result.returncode & 0xffffffff:08x}")
        if second:
            markers = (
                b"tutorial research ", b"tutorial budget ULB_RANGE 10 to 7",
                b"tutorial budget ULU_ARTILLERY 7 to 4", b"tutorial budget ULU_ASSAULTBOT 4 to 0",
                b"research ordered ULU_ASSAULTBOT progress (2/2) complete",
                b"tutorial face off (5/5)", b"tutorial building uub0801 ",
                b"tutorial strategic zoom ", b"tutorial enemy station 2 destroyed ",
                b"tutorial victory SC2_CA_TUT_02 ", b"tutorial summary requested SC2_CA_U01",
                b"stocktutorial passed SC2_CA_TUT_02",
            )
        else:
            markers = (
                b"tutorial commander ", b"lesson 6 tick ", b"tutorial gate ",
                b"tutorial generator 3 destroyed ", b"lesson 8 tick ",
                b"tutorial warehouse ", b"tutorial tank attack ", b"lesson 10 tick ",
                b"tutorial building uub0001 ", b"tutorial building uub0701 ",
                b"tutorial building uub0702 ", b"tutorial tanks ", b"tutorial modules complete,",
                b"tutorial enemy factory 2 destroyed ", b"tutorial victory SC2_CA_TUT_01 ",
                b"tutorial summary requested SC2_CA_TUT_02", b"stocktutorial passed SC2_CA_TUT_01",
            )
        for marker in markers:
            if marker not in result.stdout:
                raise RuntimeError(f"Missing tutorial output {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stocktutorial.exe")
    parser.add_argument("--second", action="store_true", help="Play Research and Strategic Mode")
    args = parser.parse_args()
    check(args.executable, args.second)
