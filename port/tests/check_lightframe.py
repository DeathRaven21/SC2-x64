"""Check player lights on Seton's Clutch using stock player units and scenery."""

import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch


def check(root):
    image = root / "lights.png"
    report = launch(root, "lightframe", [image])
    for pattern in (r"Light tick \d+ nodes \d+ directions \d+ ground [1-9]\d* units [1-9]\d* both [1-9]\d* repeat 0",
                    r"Light expiry tick \d+ fade [1-9].* pixels [1-9]\d* retained 0",
                    r"Programs \d+ additional permutations 0", r"finished \d+ callback_errors 0 fatal 0"):
        if not re.search(pattern, report):
            raise SystemExit(f"Missing light frame result {pattern}")
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid light capture")
    image.replace(BUILD / "lightframe.png")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="lightframe-", dir=BUILD) as folder:
        check(Path(folder))
