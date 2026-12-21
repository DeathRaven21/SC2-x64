"""Native offscreen post-processing over a real player frame and stock maps."""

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
    image = root / "post.png"
    report = launch(root, "postframe", [image, *maps])
    checks = [
        r"Settings 57 bloom 57 grades 28 textures 43 stars 3 depth 5",
        r"Post SC2_MP_001 bloom [1-9]\d* grade 0 star 0 focus 0 fog [1-9]\d* off 0 repeat 0",
        r"Post SC2_MP_106 bloom [1-9]\d* grade [1-9]\d* star 0 focus 0 fog 0 off 0 repeat 0",
        r"Post SC2_MP_306 bloom [1-9]\d* grade 0 star [1-9]\d* focus 0 fog 0 off 0 repeat 0",
        r"Post SC2_MP_204 bloom [1-9]\d* grade 0 star 0 focus [1-9]\d* fog 0 off 0 repeat 0",
        r"finished 283 callback_errors 0 fatal 0",
    ]
    for pattern in checks:
        if not re.search(pattern, report):
            raise SystemExit(f"Missing postprocess result {pattern}")
    if len(re.findall(r"Programs \d+ additional permutations 0", report)) != 4:
        raise SystemExit("Expected all four maps to use shipped shader permutations")
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid postprocessed image")
    image.replace(BUILD / "postframe.png")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="postframe-", dir=BUILD) as folder:
        check(Path(folder))
