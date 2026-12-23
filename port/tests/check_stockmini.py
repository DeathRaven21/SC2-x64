"""Run the offscreen player minimap check with SC2_MP_001 and the supplied shaders."""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch, publish_capture


def check(root):
    image = root / "mini.png"
    report = launch(root, "stockmini", [image])
    checks = [
        r"Tick 10 army 0 fog 1 circles 3 ",
        r"Postprocess bloom [1-9]\d* pixels before inset",
        r"Mini ok 1 icons 3 resources 0",
        r"Map changed [1-9]\d* outside 0 yellow [1-9]\d* blue [1-9]\d*",
        r"Blue icons at ",
        r"Mini ok 1 icons 3 resources 72",
        r"Mask changed [1-9]\d* deposits changed [1-9]\d*",
        r"Camera changed [1-9]\d*",
        r"Programs \d+ additional permutations 0",
        r"finished 10 callback_errors 0 fatal 0",
    ]
    for pattern in checks:
        if not re.search(pattern, report):
            raise SystemExit("Missing minimap result " + pattern)
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid minimap image")
    path = BUILD / "stockmini.png"
    publish_capture(image, path)
    print(f"Player minimap saved to {path}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockmini-", dir=BUILD) as folder:
        check(Path(folder))
