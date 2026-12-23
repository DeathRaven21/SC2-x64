"""Save and resume the first PC campaign mission for each faction in isolation."""
import argparse
import ctypes
import os
from pathlib import Path
import re
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock

MISSIONS = {"SC2_CA_U01": 4, "SC2_CA_C01": 3, "SC2_CA_I01": 4}


def check(executable, mission=None):
    executable = executable.resolve()
    for level, armies in MISSIONS.items():
        if mission and level != mission:
            continue
        with tempfile.TemporaryDirectory(prefix="stockcheckpoint-", dir=executable.parent) as folder:
            root = Path(folder)
            profile = root / "profile"
            profile.mkdir()
            (root / "data").mkdir()
            for name in ("bp.scd", "lua.old", "loc_US.scd"):
                (root / name).write_bytes(stock(name))
            env = os.environ.copy()
            for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
                env[key] = str(profile)
            env["PATH"] = str(BUILD) + os.pathsep + env["PATH"]
            run = subprocess.run(
                [executable, GAME / "gamedata", level], cwd=root, env=env,
                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                creationflags=subprocess.CREATE_NO_WINDOW, timeout=1200)
            log = run.stdout.decode("utf-8", errors="replace").replace("\r", "")
            print(log, end="", flush=True)
            if run.returncode or re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]", log):
                raise RuntimeError(f"{level} failed with 0x{run.returncode & 0xffffffff:08x}")
            for line in (f"loaded at tick 170 ({armies} armies)", "published 170 view 170 objectives 1",
                         "resumed tick 240 objectives 1", "stockcheckpoint passed"):
                if line not in log:
                    raise RuntimeError(f"Missing {level} result {line}")
            operations = re.findall(r"(?m)^operation (.*)$", log)
            objectives = re.findall(r"(?m)^Objective0 (.*)$", log)
            commanders = re.findall(r"(?m)^commander (.*)$", log)
            if operations != [f"{level} difficulty 2 skip 1"] * 2:
                raise RuntimeError(f"Mission settings changed for {level}")
            if len(objectives) != 2 or objectives[0] != objectives[1]:
                raise RuntimeError(f"Objective changed for {level}")
            if len(commanders) != 3 or len(set(commanders)) != 1:
                raise RuntimeError(f"Commander changed for {level}")
            slot = root / "mission.sav"
            if list(root.glob("*.sav*")) != [slot] or slot.stat().st_size <= 0x2028:
                raise RuntimeError(f"Checkpoint not published for {level}")
            with slot.open("rb") as stream:
                preamble = stream.read(0x2028)
            label = preamble[40 + 2 * 0x400:].decode("utf-16-le").split("\0", 1)[0]
            if label != level:
                raise RuntimeError(f"Wrong mission title {label!r} for {level}")
            print(f"Checkpoint {label} restored, {slot.stat().st_size} bytes", flush=True)


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mission", choices=MISSIONS, type=str.upper)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockcheckpoint.exe")
    args = parser.parse_args()
    check(args.executable, args.mission)
