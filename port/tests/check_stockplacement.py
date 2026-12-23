"""Render construction and drag previews on a supplied map in an unshown window."""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch, publish_capture


def check(root):
    images = [root / name for name in ("stockplacement.png", "stockblocked.png", "stockdrag.png")]
    report = launch(root, "stockplacement", images)
    for pattern in (
        r"Selection pixels 10660",
        r"Preview 662\.0 351\.0 d8d80000 state 1 tiles 36 draws [1-9]\d* pixels [1-9]\d+",
        r"Preview [\d.]+ [\d.]+ d800d800 state 0 tiles 36 draws [1-9]\d* pixels [1-9]\d+",
        r"Programs \d+ additional permutations 0",
        r"finished 280 callback_errors 0 fatal 0",
    ):
        if not re.search(r"(?m)^" + pattern + r"\r?$", report):
            raise SystemExit("Missing stock placement result " + pattern)
    for image in images:
        with image.open("rb") as stream:
            if stream.read(8) != b"\x89PNG\r\n\x1a\n":
                raise SystemExit(f"Invalid preview image {image.name}")
        publish_capture(image, BUILD / image.name)
    print(f"Saved open, blocked and selection preview images to {BUILD}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockplacement-", dir=BUILD) as folder:
        check(Path(folder))
