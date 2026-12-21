"""Exercise stock reflections and water quality changes with an offscreen D3D9 device."""

import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch


def check(root):
    image = root / "water.png"
    report = launch(root, "waterframe", [image])
    for pattern in (
        r"Water SC2_MP_001 quality 3 flags 111 active 1 models [1-9]\d* draws [1-9]\d*",
        r"Water SC2_MP_106 quality 2 flags 001 active 1 models 0 draws 0",
        r"Water SC2_CA_U05 quality 3 flags 011 active 1 models 0 draws 0",
        r"Water SC2_MP_306 quality 3 .*active 0 models 0 draws 0 changed 0",
        r"finished 280 callback_errors 0 fatal 0",
    ):
        if not re.search(pattern, report):
            raise SystemExit(f"Missing water result {pattern}")
    if len(re.findall(r"Programs \d+ additional permutations 0", report)) != 4:
        raise SystemExit("Unexpected shader variant")
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid water image")
    image.replace(BUILD / "waterframe.png")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="waterframe-", dir=BUILD) as folder:
        check(Path(folder))
