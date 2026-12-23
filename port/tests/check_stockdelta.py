"""Check Delta Force with the stock campaign scripts and native input.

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


def check(executable, full=False, defeat=False):
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stockdelta-", dir=executable.parent) as folder:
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
        if defeat and full:
            raise ValueError("Choose one Delta Force route")
        if defeat:
            args.append("--defeat")
        if full:
            args.append("--full")
        result = subprocess.run(
            args, cwd=root, timeout=900,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=env)
        print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
        if result.returncode:
            raise SystemExit(f"Delta Force exited with 0x{result.returncode & 0xffffffff:08x}")
        markers = [
            b"campaign viewport SC2_CA_I01 seed 73531",
            b"first frame 0 units 2038 entities 4 armies",
            b"delta opening ready 31 dialogue ",
            b"delta Sink or Swim, six waves with 22 destroyers, 11 battleships and three carriers",
            b"stockdelta passed SC2_CA_I01",
        ]
        if defeat:
            markers += [
                b"delta blockade below half", b"delta four barges destroyed",
                b"delta gate ucs0103", b"delta loss I02 unavailable restart btn_replayop",
            ]
        else:
            markers += [
                b"delta two civilian extractors captured", b"build uib0801", b"build uib0701", b"build uib0702", b"build uib0001",
                b"delta group uil0104 12 selected", b"delta group uil0101 8 selected",
                b"delta group uil0105 4 selected", b"delta move rally",
                b"delta research ILB_RANGE", b"delta research ILB_BUILDCOST", b"delta research ILB_DAMAGE",
                b"delta production offense", b"delta attack ucs0105", b"delta fleet cleared 3/36",
            ]
        if full:
            markers += [f"delta wave {i} entered".encode() for i in range(1, 7)]
            markers += [
                b"delta production defense", b"delta research ILU_WILFINDJA", b"delta research ILB_TRAINING1",
                b"delta Ripped to Shreds", b"delta fleet cleared 36/36", b"delta Blockhead",
                b"delta summary 4 completed goals requested SC2_CA_I02",
                b"delta victory SC2_CA_I01 goals 4 unlocked SC2_CA_I02",
            ]
        for marker in markers:
            if marker not in result.stdout:
                raise RuntimeError(f"Missing Delta Force output {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockdelta.exe")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--full", action="store_true", help="Win Delta Force and check the I02 request")
    group.add_argument("--defeat", action="store_true", help="Let the fleet break through and request Replay Operation")
    args = parser.parse_args()
    check(args.executable, args.full, args.defeat)
