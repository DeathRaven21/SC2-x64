"""Run local campaign openings through the actual PC scenes, Lua and simulator.

Build port64_stockcampaign.exe first. Each launch has an in-memory profile,
private Lua states and one local client. The test neither displays a window
nor plays media. See port_stockcampaign.cpp for the virtual frame clock.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


CASES = (("SC2_CA_U01", "intro"), ("SC2_CA_U01", "skip"),
         ("SC2_CA_C01", "skip"), ("SC2_CA_I01", "skip"),
         ("SC2_CA_TUT_01", "intro"))
EXTRA = (("SC2_CA_C01", "intro"), ("SC2_CA_I01", "intro"))


def check(executable, mission=None, mode=None, extended=False):
    cases = CASES + EXTRA if extended or mode == "intro" else CASES
    selected = [(level, branch) for level, branch in cases
                if (not mission or level == mission) and (not mode or branch == mode)]
    if not selected:
        raise ValueError("The tutorial requires the scripted opening")
    data = GAME / "gamedata"
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stockcampaign-", dir=executable.parent) as folder:
        root = Path(folder)
        (root / "data").mkdir()
        for name in ("bp.scd", "lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        for level, branch in selected:
            print(f"Testing {level} ({branch})", flush=True)
            result = subprocess.run(
                [executable, data, level, branch], cwd=root, timeout=900,
                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
                env=dict(os.environ, PATH=str(BUILD) + os.pathsep + os.environ["PATH"]))
            print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
            if result.returncode:
                raise SystemExit(f"{level} exited with 0x{result.returncode & 0xffffffff:08x}")
            if f"stockcampaign passed {level} {branch}".encode() not in result.stdout:
                raise RuntimeError(f"Missing completion line for {level} {branch}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mission", choices=sorted({level for level, _ in CASES}), type=str.upper)
    parser.add_argument("--mode", choices=("intro", "skip"))
    parser.add_argument("--extended", action="store_true", help="Also run the C01 and I01 openings")
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockcampaign.exe")
    args = parser.parse_args()
    check(args.executable, args.mission, args.mode, args.extended)
