"""Render the original replay scene over a running local recording on a hidden device."""

import ctypes
from pathlib import Path
import re
import subprocess
import tempfile

from check_shaderbuild import BUILD, DATA, bundle
from check_stockreplay import fixture, launch, stage


def check(root):
    stage(root)
    name = "Battle.SC2Replay"
    fixture(root / "Taken.SC2Replay", b"unrelated")
    if len(launch(root, "record", name)) != 485:
        raise SystemExit("Incomplete recording")
    before = (root / name).read_bytes()
    bundle(root, False)
    image = root / "preview.png"
    result = subprocess.run([BUILD / "port64_stockreplayhud.exe", DATA, root / "effects.scd",
                             image, name], cwd=root, stderr=subprocess.STDOUT,
                            stdout=subprocess.PIPE, timeout=540)
    report = result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    if result.returncode:
        raise SystemExit(f"Replay HUD exited with 0x{result.returncode & 0xffffffff:08x}")
    for pattern in (r"Replay HUD ticks 485 sizes 1280x720 1366x768 changed [1-9]\d{4,}",
                    r"Programs \d+ additional permutations 0",
                    r"replay finished 485 beats 485 commands 10"):
        if not re.search(pattern, report):
            raise SystemExit("Missing replay HUD result " + pattern)
    if (root / name).read_bytes() != before:
        raise SystemExit("Replay changed on read")
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid replay image")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="replay-hud-", dir=BUILD) as folder:
        check(Path(folder))
