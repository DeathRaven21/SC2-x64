"""Test the Cybran Land Emergence research callback and two Move orders."""
import ctypes
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, stage


def check(root):
    stage(root)
    result = subprocess.run([BUILD / "port64_stocklegs.exe"], cwd=root, timeout=120,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    log = result.stdout.decode("utf-8", errors="replace")
    print(log, end="")
    if result.returncode or "callback_errors 0 fatal 0" not in log:
        raise SystemExit("Stock ship movement failed")
    if not re.search(r"started CSP_LANDWALKING \d+ motion 3 path 0 layer 8", log):
        raise SystemExit("Expected a water-only destroyer")
    if "upgraded CSP_LANDWALKING motion 9 path 4 layer 8" not in log:
        raise SystemExit("Expected floating amphibious movement")
    if "later motion 9 path 4 layer 8" not in log:
        raise SystemExit("Missing research inheritance on the next destroyer")
    if re.findall(r"arrival \d+ layer (\d+)", log) != ["1", "8"]:
        raise SystemExit("Expected completed moves to dry land and back to sea")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stocklegs-", dir=BUILD) as directory:
        check(Path(directory))
