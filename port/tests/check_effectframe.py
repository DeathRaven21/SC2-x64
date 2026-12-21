"""Render the supplied Seton's Clutch construction and combat effects offscreen.

Run python -B tests/check_effectframe.py to check both stock sessions. The
optional build and combat arguments select individual sessions.
"""
import ctypes
from pathlib import Path
import re
import sys
import tempfile

from check_stockframe import BUILD, launch


def check(root, mode):
    image = root / "effect.png"
    report = launch(root, "effectframe", [image, "--" + mode])
    checks = [
        r"Programs \d+ additional permutations 0",
        r"finished \d+ callback_errors 0 fatal 0",
    ]
    if mode == "build":
        checks.append(r"Placed distortion \d+ particles [1-9]\d* changed [1-9]\d* repeat 0")
    for pattern in checks:
        if not re.search(pattern, report):
            raise SystemExit("Missing effect result " + pattern)
    samples = re.findall(
        r"Sample (\d+) particles (\d+) trails (\d+) beams (\d+) changed (\d+) "
        r"repeat (\d+) isolated (\d+)", report)
    ticks = [int(row[0]) for row in samples]
    if mode == "build" and ticks != [60, 150, 240]:
        raise SystemExit("Incomplete construction sample")
    if mode == "combat" and (len(ticks) != 4 or min(ticks) <= 1300):
        raise SystemExit("Incomplete combat sample")
    visible = 0
    for tick, particles, trails, beams, changed, repeat, isolated in samples:
        if int(repeat):
            raise SystemExit(f"Different pixels on redraw at tick {tick}")
        kind = trails if mode == "combat" else beams
        if min(map(int, (particles, kind, changed, isolated))) > 0:
            visible += 1
    if not visible:
        raise SystemExit("Expected both particles and a visible isolated effect in " + mode)
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid effect image")
    output = BUILD / ("effectframe-" + mode + ".png")
    image.replace(output)
    print(f"Verified {visible} isolated {mode} frames, saved {output}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    for mode in sys.argv[1:] or ["build", "combat"]:
        if mode not in ("build", "combat"):
            raise SystemExit("Expected build or combat")
        with tempfile.TemporaryDirectory(prefix="effectframe-", dir=BUILD) as folder:
            check(Path(folder), mode)
