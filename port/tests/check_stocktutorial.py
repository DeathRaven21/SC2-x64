"""Run the PC tutorial through its first camera lesson on a virtual desktop.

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


def check(executable):
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stocktutorial-", dir=executable.parent) as folder:
        root = Path(folder)
        (root / "data").mkdir()
        for name in ("bp.scd", "lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        result = subprocess.run(
            [executable, GAME / "gamedata"], cwd=root, timeout=900,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=dict(os.environ, PATH=str(BUILD) + os.pathsep + os.environ["PATH"]))
        print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
        if result.returncode:
            raise SystemExit(f"Tutorial exited with 0x{result.returncode & 0xffffffff:08x}")
        if b"stocktutorial passed" not in result.stdout:
            raise RuntimeError("Missing tutorial completion line")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stocktutorial.exe")
    check(parser.parse_args().executable)
