"""Check shadows on Seton's Clutch using stock player units and scenery."""

import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch


def check(root):
    image = root / "shadows.png"
    report = launch(root, "shadowframe", [image])
    views = re.findall(r"^Shadow [12] .* changed [1-9]\d* clear [1-9]\d* off 0 repeat 0", report, re.M)
    if len(views) != 4:
        raise SystemExit("Expected four repeatable shadow views")
    for pattern in (r"Programs \d+ additional permutations 0", r"finished 280 callback_errors 0 fatal 0"):
        if not re.search(pattern, report):
            raise SystemExit(f"Missing shadow frame result {pattern}")
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid shadow capture")
    image.replace(BUILD / "shadowframe.png")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="shadowframe-", dir=BUILD) as folder:
        check(Path(folder))
