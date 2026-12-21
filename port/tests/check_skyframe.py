"""Offscreen sky, texture and occlusion checks on shipped map data."""

import ctypes
import re
import tempfile
import zipfile
from pathlib import Path

from check_stockframe import BUILD, DATA, launch


def check(root):
    maps = []
    for archive in ("maps.scd", "z_dlc1.scd"):
        with zipfile.ZipFile(DATA / archive) as files:
            maps.extend(sorted(n.split("/")[1] for n in files.namelist()
                               if n.lower().endswith(".info.win.bdf")))
    image = root / "sky.png"
    report = launch(root, "skyframe", [image, *maps])
    for pattern in (r"Sky horizon \d+ filled \d+ preserved \d+ repeat 1 reload 1",
                    r"Programs \d+ additional permutations 0",
                    r"Sky checked 57 maps [1-9]\d+ distinct cube textures"):
        if not re.search(pattern, report):
            raise SystemExit(f"Missing sky frame result {pattern}")
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid sky capture")
    image.replace(BUILD / "skyframe.png")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="skyframe-", dir=BUILD) as folder:
        check(Path(folder))
