"""Run the offscreen PC construction panel check with SC2_MP_001 and the supplied shaders."""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch, publish_capture


def check(root):
    image = root / "tray.png"
    report = launch(root, "stocktray", [image])
    checks = [
        r"Tick 10 visible 0 tab 0 ",
        r"Tick 10 visible 1 tab 1 builder 0 uub0001 uub0002 uub0003 .* uub0702 ",
        r"Tick 10 visible 1 tab 2 builder 0 uub0301 uub0302",
        r"Tick 10 visible 1 tab 3 builder 0",
        r"Tick \d+ visible 1 tab 1 builder [1-9]\d* uul0002 uul0101 ",
        r"Tick \d+ visible 1 tab 2 builder [1-9]\d* uum0111 ",
        r"Factory queue \d+ count 3",
        r"Panel pixels [1-9]\d{4,}",
        r"Confirmed uul0101 at \d+",
        r"Selection 3 units 2 groups include 2 exclude 1",
        r"Cargo 3 passengers 2 groups 5 toggles 2 passengers in predicted unload",
        r"Programs \d+ additional permutations 0",
        r"finished \d+ callback_errors 0 fatal 0",
    ]
    for pattern in checks:
        if not re.search(pattern, report):
            raise SystemExit("Missing construction panel result " + pattern)
    for src, dest in (
        (image, "stocktray.png"),
        (root / "tray.png.selection.png", "stockselection.png"),
        (root / "tray.png.cargo.png", "stockcargo.png"),
    ):
        with src.open("rb") as stream:
            if stream.read(8) != b"\x89PNG\r\n\x1a\n":
                raise SystemExit(f"Invalid panel image {dest}")
        publish_capture(src, BUILD / dest)
        print(f"Player panel saved to {BUILD / dest}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stocktray-", dir=BUILD) as folder:
        check(Path(folder))
