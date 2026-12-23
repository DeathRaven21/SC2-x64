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


def check_rules(report, levels):
    """Each campaign launch, including a restored one, uses the same UI and sim catalog."""
    uid = "6AAFE20A-E851-11DB-B8BE-ECC755D89593"
    expected = []
    for level in levels:
        expected.extend((
            f"campaign rules {level} selected {uid} active {uid} commander size 1 transport slots 15",
            "campaign research CBA_MASSCONVERSION column 5 row 6",
        ))
    lines = [s for s in report.splitlines() if s.startswith(("campaign rules ", "campaign research "))]
    if lines != expected:
        raise RuntimeError(f"Missing or inconsistent campaign rules for {levels}. Saw {lines}")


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
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        env["PATH"] = str(BUILD) + os.pathsep + env["PATH"]
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        for level, branch in selected:
            print(f"Testing {level} ({branch})", flush=True)
            result = subprocess.run(
                [executable, data, level, branch], cwd=root, timeout=900,
                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
                env=env)
            print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
            if result.returncode:
                raise SystemExit(f"{level} exited with 0x{result.returncode & 0xffffffff:08x}")
            check_rules(result.stdout.decode("utf-8", "replace"), [level])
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
