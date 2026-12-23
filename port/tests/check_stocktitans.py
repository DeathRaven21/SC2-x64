"""Check Titans of Industry with the stock campaign scripts and native input.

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


def check(executable, full=False, brutal=False):
    if full and brutal:
        raise ValueError('choose either the gantries or Brutal Conqueror')
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stocktitans-", dir=executable.parent) as folder:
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
        if full:
            args.append("--full")
        if brutal:
            args.append("--brutal")
        result = subprocess.run(
            args, cwd=root, timeout=900,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=env)
        print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
        if result.returncode:
            raise SystemExit(f"Titans of Industry exited with 0x{result.returncode & 0xffffffff:08x}")
        markers = (
            b"campaign viewport SC2_CA_U04 seed 73531", b"titans opening ready ",
            b"titans Big and Deadly (2/2) and Research Technology (1/1)",
            b"titans research UAP_SHIELDS ", b"stocktitans passed SC2_CA_U04",
        )
        if not brutal:
            markers += (b"titans Bravo six buildings transferred",)
        if full or brutal:
            markers += (
                b"titans home defense ", b"titans northern flight ", b"titans Cool Off Coleman ",
                b"titans attack uul0001 ",
            )
        if full:
            markers += (
                b"titans Charlie six buildings transferred", b"titans profile allSecondary true completed 5 of 5",
                b"titans victory SC2_CA_U04 captured goals 5 unlocked SC2_CA_U05",
            )
        if brutal:
            markers += (
                b"titans Brutal Conqueror earned without either capture",
                b"titans profile allSecondary true completed 4 of 6",
                b"titans victory SC2_CA_U04 brutal goals 6 unlocked SC2_CA_U05",
            )
        for marker in markers:
            if marker not in result.stdout:
                raise RuntimeError(f"Missing Titans of Industry output {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stocktitans.exe")
    route = parser.add_mutually_exclusive_group()
    route.add_argument("--full", action="store_true", help="Capture both enemy platforms and defeat Coleman")
    route.add_argument("--brutal", action="store_true", help="Defeat Coleman without capturing either platform")
    args = parser.parse_args()
    check(args.executable, args.full, args.brutal)
