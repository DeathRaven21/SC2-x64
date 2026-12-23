"""Check PC startup clips, skip input and the transition to the title in one hidden player."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch
from check_stockmenu import capture


def check(root, size=(1280, 768), game=False):
    image = root / "startup"
    args = ["--test-splash", image, "/windowed", *map(str, size)]
    report = launch(root, "stockplay", args, timeout=1200, game=game).replace("\r", "")
    expected = [
        ("black_SE", 94, "30.000"),
        ("gpglogo", 118, "24.000"),
        ("FMV_AMD", 272, "29.970"),
        ("FMV_Criware", 151, "30.000"),
        ("FMV_Alienware", 92, "29.970"),
        ("FMV_Legal", 92, "30.000"),
    ]
    paths = [name for name, _, _ in expected]
    paths[5:5] = ["none"] * 4
    requests = [f"Startup request {i} /movies/{name}.usm found {int(name != 'none')}"
                for i, name in enumerate(paths, 1)]
    clips = [f"Startup clip {i} 1280x720 {count} frames {fps} fps"
             for i, (_, count, fps) in enumerate(expected, 1)]
    if (re.findall(r"^Startup request .*", report, re.M) != requests
            or re.findall(r"^Startup clip .*", report, re.M) != clips):
        raise RuntimeError("Unexpected PC startup movie order, timing or resolution")
    for line in ("Startup 10 requests 6 clips 819 frames 6 captures",
                 "Title movie 1280x720 1600 frames 30.000 fps",
                 "Startup skip, movies and title handoff passed"):
        if report.count(line) != 1:
            raise RuntimeError(f"Missing or repeated transition {line}")
    frames = set()
    for i, (name, _, _) in enumerate(expected, 1):
        capture(Path(f"{image}.{i}.png"), f"startup-{name}", frames, size)
    capture(Path(f"{image}.title.png"), "startup-title", frames, size)
    if (root / "x64-profile").exists():
        raise RuntimeError("Unexpected player profile")
    print("All PC opening clips and the title displayed at", *size)


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    options = parser.parse_args()
    for size in ((1280, 720), (1280, 768)):
        with tempfile.TemporaryDirectory(prefix="opening-", dir=BUILD) as folder:
            check(Path(folder), size, options.game)
