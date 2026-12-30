"""Exercise the local controller through the hidden x64 renderer."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch
from check_stockmenu import capture


def check(root, game=False):
    image = root / "pad.png"
    report = launch(root, "stockplay", ["--test-controller", image], timeout=900, game=game)
    if ("Keyboard checked 117 bindings, 2 repeats, camera modifiers and focus loss" not in report
            or "Controller loaded all 18 PC button, stick and trigger mappings" not in report
            or "Split view zoom, mouse selection and single view restore passed" not in report
            or "Legacy chat navigation, text editing and focus release passed" not in report
            or "Right hold timing, attack sweep, release, cancellation and engineer move passed" not in report
            or "Controller center, Guard/Assist and cancel passed" not in report
            or "Controller right trigger waypoint and ability focus passed" not in report
            or "Controller warning stayed open across disconnect and held reconnect" not in report
            or not re.search(r"Controller warning, mouse, reconnect latch and disconnect passed [1-9]\d+ polls", report)
            or not re.search(r"finished \d+ callback_errors 0 fatal 0", report)):
        raise SystemExit("Controller test did not finish")
    if any(root.glob("*.sav")) or any(root.glob("*.SC2Replay*")):
        raise SystemExit("Unexpected local game files")
    pictures = set()
    for suffix in ("center", "commands", "guard", "threshold", "waypoint", "warning", "pc", "paint"):
        capture(Path(f"{image}.{suffix}.png"), "pad-" + suffix, pictures)
    print("Controller input, rendering, dialog and handoff passed")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="pad-", dir=BUILD) as folder:
        check(Path(folder), args.game)
