"""Research and activate ACU Hunker, reload, then compare its full cooldown."""
import ctypes
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import stage
from check_shaderbuild import BUILD, DATA


def check(root):
    stage(root)
    exe = BUILD / "port64_stockability.exe"
    result = subprocess.run([exe, DATA], cwd=root, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, timeout=1000)
    log = result.stdout.decode("utf-8", errors="replace")
    print(log, end="")
    if result.returncode:
        raise SystemExit(f"stockability exited with 0x{result.returncode & 0xffffffff:08x}")
    saved = re.search(r"Saved tick (\d+) shield (\d+) effects 3/5", log)
    loaded = re.search(r"Loaded tick (\d+) shield (\d+) effects 3/5", log)
    if not saved or not loaded or saved.groups() != loaded.groups():
        raise SystemExit("Hunker shield or active links changed")
    if log.count(f"Ready tick {int(saved[1]) + 120}") != 2:
        raise SystemExit("Incomplete cooldown comparison")
    if not re.search(r"finished \d+ callback_errors 0 fatal 0", log):
        raise SystemExit("Script error during Hunker test")
    if not (root / "active.sav").is_file():
        raise SystemExit("Missing private save")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockability-", dir=BUILD) as folder:
        check(Path(folder))