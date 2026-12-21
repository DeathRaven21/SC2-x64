"""Check a client research purchase through the simulation and its published result."""
import ctypes
import re
import subprocess
import tempfile
from pathlib import Path

from check_skirmish import BUILD, stage


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="research-", dir=BUILD) as folder:
        root = Path(folder)
        stage(root)
        run = subprocess.run([BUILD / "port64_stockresearch.exe"], cwd=root,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=150)
        report = run.stdout.decode("utf-8", errors="replace")
        print(report, end="")
        if run.returncode:
            raise SystemExit(f"Research failed with 0x{run.returncode & 0xffffffff:08x}")
        for pattern in (
            r"research tooltips 171 resolved usage 24 unlocks 42",
            r"research groups 14 nodes 296 points [1-9]\d*",
            r"completed ULB_REGENERATION ULB_RADAR tick [1-9]\d*",
            r"finished 80 callback_errors 0 fatal 0",
        ):
            if not re.search(r"(?m)^" + pattern, report):
                raise SystemExit(f"Missing {pattern}")
