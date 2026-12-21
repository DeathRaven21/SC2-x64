"""Issue a stock move and render its command marker in an offscreen player frame."""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch


def check(root):
    image = root / "orders.png"
    report = launch(root, "orderframe", [image])
    for pattern in (
        r"Order selection [1-9]\d* pixels tick 10",
        r"Marker move [1-9]\d* animated [1-9]\d* repeat 0 expired 0",
        r"Order immediate difference 0",
        r"Fallback flag [1-9]\d* removed 0",
        r"Order sprite [1-9]\d* rotated [1-9]\d* expired 0",
        r"Programs \d+ additional permutations 0",
        r"finished 10 callback_errors 0 fatal 0",
    ):
        if not re.search(pattern, report):
            raise SystemExit(f"Missing order frame result {pattern}")
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid order image")
    image.replace(BUILD / "orderframe.png")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="orderframe-", dir=BUILD) as folder:
        check(Path(folder))
