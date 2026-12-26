"""Check the PC tutorials with the stock campaign scripts and native input.

This native-only regression uses an isolated local profile and runs the supplied
scenario and UI scripts. It does not open a window or access a physical cursor.
"""
import argparse
import math
import os
from pathlib import Path
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def camera_sample(fields):
    values = tuple(map(float, fields))
    if len(values) != 6 or not all(math.isfinite(v) for v in values):
        raise ValueError("Invalid tutorial camera sample")
    return values


def recorded_camera(text):
    rows = [line.removeprefix("info: ") for line in text.splitlines()]
    events = [row.split()[1:] for row in rows if row.startswith("SC2TUT ")]
    if ([e[:1] for e in events] != [[k] for k in ("START", "BEFORE", "AFTER", "INPUT", "POSE", "POSE", "POSE", "EXIT")]
            or events[0][1:] != ["/maps/SC2_CA_TUT_01/SC2_CA_TUT_01.scmap", "73531", "4", "2"]
            or events[-1] != ["EXIT"] or len(events[3]) != 2):
        raise ValueError("Missing PC tutorial camera sequence")
    times = [float(row[1]) for row in events[1:7] if len(row) > 1]
    if (len(times) != 6 or not all(map(math.isfinite, times)) or times[0] <= 0
            or times[0] != times[1] or abs(times[2] - times[3]) > .000001
            or times[1] > times[3] or times[3:] != sorted(times[3:])):
        raise ValueError("Invalid PC tutorial camera order")
    before, after = [camera_sample(row[2:]) for row in events[1:3]]
    if abs(before[0] - 433) > .1 or abs(before[3] - 50) > .001 or not 49 < after[3] < 50:
        raise ValueError("Expected the first tutorial unlock")
    for row in events[4:7]:
        compare_pose(after, camera_sample(row[2:]))
    return before, after


def compare_pose(expected, observed):
    for key, a, b in zip(("x", "y", "z", "zoom", "heading", "pitch"), expected, observed):
        # Nine significant digits preserve float values at map scale.
        if abs(a - b) > .0001:
            raise ValueError(f"Tutorial camera changed {key} from {a} to {b}")


def check_camera(text, expected):
    rows = [line.split()[2:] for line in text.splitlines() if line.startswith("tutorial camera ")]
    if [row[:1] for row in rows] != [["before"], ["after"]]:
        raise ValueError("Missing native tutorial camera samples")
    for reference, row in zip(expected, rows):
        compare_pose(reference, camera_sample(row[1:]))


def check(executable, second=False, pc_camera=None):
    if pc_camera and second:
        raise ValueError("A PC camera log applies to the first tutorial only")
    camera = recorded_camera(pc_camera.read_text(encoding="utf-8-sig", errors="replace")) if pc_camera else None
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
        if camera:
            args.extend(["--camera", *map(str, camera[0])])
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
                b"tutorial returned camera ", b"tutorial commander ", b"lesson 6 tick ", b"tutorial gate ",
                b"tutorial generator 3 destroyed ", b"lesson 8 tick ",
                b"tutorial warehouse ", b"tutorial tank attack ", b"lesson 10 tick ",
                b"tutorial building uub0001 ", b"tutorial building uub0701 ",
                b"tutorial building uub0702 ", b"tutorial tanks ", b"tutorial modules complete,",
                b"tutorial enemy factory 2 destroyed ", b"tutorial victory SC2_CA_TUT_01 ",
                b"tutorial summary requested SC2_CA_TUT_02", b"stocktutorial passed SC2_CA_TUT_01",
            )
        if camera:
            check_camera(result.stdout.decode("utf-8", errors="replace"), camera)
            print("PC tutorial camera matched before and after release")
        for marker in markers:
            if marker not in result.stdout:
                raise RuntimeError(f"Missing tutorial output {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stocktutorial.exe")
    parser.add_argument("--second", action="store_true", help="Play Research and Strategic Mode")
    parser.add_argument("--pc-camera", type=Path, help="Replay the first tutorial camera sample from the PC log")
    args = parser.parse_args()
    check(args.executable, args.second, args.pc_camera)
