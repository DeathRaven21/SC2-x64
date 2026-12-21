"""Compare terrain scenery in eight offscreen views of the supplied skirmish."""

import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch


def check(root):
    image = root / "grove.png"
    report = launch(root, "propframe", [image])
    views = re.findall(r"^Props [0-9].* drift 0 direct (\d+) levels", report, re.M)
    if len(views) != 8:
        raise SystemExit("Expected eight repeatable prop views")
    for pattern in (r"Props simulation 2207 models 2207 resources 2207 shown 2207",
                    r"Programs \d+ additional permutations 0",
                    r"finished 10 callback_errors 0 fatal 0"):
        if not re.search(pattern, report):
            raise SystemExit(f"Missing prop frame result {pattern}")
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid grove capture")
    image.replace(BUILD / "propframe.png")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="propframe-", dir=BUILD) as folder:
        check(Path(folder))
