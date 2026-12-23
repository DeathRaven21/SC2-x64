"""Exercise the user cursor and its animated textures on a supplied map in an unshown window."""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch, publish_capture


def check(root):
    images = [root / name for name in ("stockcursor.png", "stockpoint.png", "stockpatrol.png")]
    report = launch(root, "stockcursor", images)
    for pattern in (
        r"Normal hotspot 2 2 changed [1-9]\d* pixels at \d+ \d+",
        r"Build hotspot 2 2 changed [1-9]\d* pixels at \d+ \d+",
        r"Patrol hotspot 15 15 changed [1-9]\d* pixels at \d+ \d+",
        r"Attack hotspot 15 15 changed [1-9]\d* pixels at \d+ \d+",
        r"HUD crossing restored waypoint and attack cursors",
        r"Programs \d+ additional permutations 0",
        r"finished 280 callback_errors 0 fatal 0",
    ):
        if not re.search(r"(?m)^" + pattern + r"\r?$", report):
            raise SystemExit("Missing stock cursor result " + pattern)
    for image in images:
        with image.open("rb") as stream:
            if stream.read(8) != b"\x89PNG\r\n\x1a\n":
                raise SystemExit(f"Invalid cursor image {image.name}")
        publish_capture(image, BUILD / image.name)
    print(f"Saved normal, build and patrol cursor images to {BUILD}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockcursor-", dir=BUILD) as folder:
        check(Path(folder))
