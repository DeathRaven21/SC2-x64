"""Run the offscreen player-vision check with SC2_MP_001 and the supplied shaders."""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch, publish_capture


def check(root):
    image = root / "fog.png"
    report = launch(root, "stockvision", [image])
    checks = [
        r"Tick 10 army 0 fog 1 circles 3 ",
        r"Mask 512x512 lit [1-9]\d* edge [1-9]\d* other 0 center 255",
        r"Depth lit [1-9]\d* dark [1-9]\d* edge [1-9]\d* changed [1-9]\d* rounded \d+ errors 0",
        r"Observer, disabled and repeat paths matched",
        r"Move tick 130 changed [1-9]\d* interpolated [1-9]\d*",
        r"Programs \d+ additional permutations 0",
        r"finished 130 callback_errors 0 fatal 0",
    ]
    for pattern in checks:
        if not re.search(pattern, report):
            raise SystemExit("Missing visibility result " + pattern)
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid visibility image")
    path = BUILD / "stockvision.png"
    publish_capture(image, path)
    print(f"Player visibility saved to {path}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockvision-", dir=BUILD) as folder:
        check(Path(folder))
