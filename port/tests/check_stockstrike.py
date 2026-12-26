"""Check Strike While Cold with the stock campaign scripts and native input.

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


def check(executable, full=False):
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stockstrike-", dir=executable.parent) as folder:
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
        result = subprocess.run(
            args, cwd=root, timeout=900,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=env)
        print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
        if result.returncode:
            raise SystemExit(f"Strike While Cold exited with 0x{result.returncode & 0xffffffff:08x}")
        markers = (
            b"campaign viewport SC2_CA_U03 seed 73531", b"strike opening ready ",
            b"strike research USU_BATTLESHIP ", b"strike attack ucs0103 ", b"strike mass attack (4/4)",
            b"strike phase two ", b"strike research USU_ATLANTIS ",
            b"strike placement 15 combinations verified", b"strike selected Experimental tab",
            b"strike Master of the Seas", b"stockstrike passed SC2_CA_U03",
        )
        if full:
            markers += (
                b"strike Get Kraken surfaced and dived ", b"strike Gauge escaped ",
                b"strike attack ucx0101 ", b"strike Left Behind (3/3)", b"strike victory SC2_CA_U03 goals 6 unlocked SC2_CA_U04",
            )
        for marker in markers:
            if marker not in result.stdout:
                raise RuntimeError(f"Missing Strike While Cold output {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockstrike.exe")
    parser.add_argument("--full", action="store_true", help="Play through all six goals and victory")
    args = parser.parse_args()
    check(args.executable, args.full)
