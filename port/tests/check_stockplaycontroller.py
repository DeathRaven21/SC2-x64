"""Exercise the local controller through the hidden x64 renderer."""
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch
from check_stockmenu import capture


def check(root):
    image = root / "pad.png"
    report = launch(root, "stockplay", ["--test-controller", image], timeout=900)
    if ("Controller center, Guard/Assist and cancel passed" not in report
            or not re.search(r"Controller warning, mouse, reconnect latch and disconnect passed [1-9]\d+ polls", report)
            or not re.search(r"finished \d+ callback_errors 0 fatal 0", report)):
        raise SystemExit("Controller test did not finish")
    if any(root.glob("*.sav")) or any(root.glob("*.SC2Replay*")):
        raise SystemExit("Unexpected local game files")
    pictures = set()
    for suffix in ("center", "commands", "guard", "warning", "pc"):
        capture(Path(f"{image}.{suffix}.png"), "pad-" + suffix, pictures)
    print("Controller input, rendering, dialog and handoff passed")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="pad-", dir=BUILD) as folder:
        check(Path(folder))
