"""Compare Seton's Clutch terrain with and without the player decal updates.

Run python -B tests/check_groundframe.py from port after building the opt-in
native fixture. The game data stays read-only and the D3D9 window stays hidden.
"""
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch


def check(root):
    image = root / "terrain.png"
    report = launch(root, "groundframe", [image])
    checks = [
        r"Tick 10 added 72 removed 0 retained 72 groups 1 uploads 1",
        r"Synthetic removal delta 0 restored delta 0",
        r"Programs \d+ additional permutations 0",
        r"finished 10 callback_errors 0 fatal 0",
    ]
    for pattern in checks:
        if not re.search(pattern, report):
            raise SystemExit("Missing ground frame result " + pattern)
    sites = re.findall(r"Sites (\d+) marked (\d+) outside 0", report)
    if len(sites) != 2 or any(int(n) == 0 or n != marked for n, marked in sites):
        raise SystemExit("Missing decal at an in-view site")
    if len(re.findall(r"Changed [1-9]\d+ repeat 0", report)) != 2:
        raise SystemExit("Missing two stable terrain views")
    with image.open("rb") as f:
        if f.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid terrain frame")
    output = BUILD / "groundframe.png"
    image.replace(output)
    print(f"Marked terrain saved to {output}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="groundframe-", dir=BUILD) as folder:
        check(Path(folder))
