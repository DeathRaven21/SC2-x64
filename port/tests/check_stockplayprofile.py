"""Reopen the native PC title with its own local options or campaign progress."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockcampaignplay import check_report
from check_stockframe import BUILD, launch
from check_stockmenu import capture


def check(root, campaign=False, *, game=False):
    path = root / "profile.png"
    mode = "--test-profile-wave" if campaign else "--test-profile"
    report = launch(root, "stockplay", [mode, path], timeout=6000 if campaign else 900, game=game).replace("\r", "")
    folder = root / "x64-profile" / "Gas Powered Games" / "Supreme Commander 2"
    saved = folder / "Game.prefs"
    if (not saved.is_file() or list(folder.iterdir()) != [saved] or list(root.glob("*.sav*"))
            or re.search(r"^callback |callback_errors [1-9]|fatal [1-9]|Could not save|Invalid local Game", report, re.M)):
        raise SystemExit("Unexpected local profile, save or script error")
    data = saved.read_bytes()
    frames = set()
    if campaign:
        normal, marker, opened = report.partition("Reopening local campaign profile\n")
        if not marker:
            raise SystemExit("Campaign profile was never reopened")
        check_report(normal, "wave")
        if ("Local campaign reopened with Prime Target won, Off Base available and U03 locked" not in opened
                or opened.count("Title movie ") != 1 or b"SC2_CA_U01" not in data):
            raise SystemExit("Previous victory missing at the new campaign menu")
        capture(Path(f"{path}.unlocked.png"), "profile-campaign", frames)
    else:
        if (report.count("Title movie ") != 2 or "Local profile accepted wheel 45" not in report
                or "Local profile reopened and cancelled wheel 45" not in report
                or report.count("Local profile retained Display Tooltips off") != 2
                or b"wheel_sensitivity" not in data or b"tooltips" not in data):
            raise SystemExit("The title did not retain accepted settings")
        for label in ("before", "reopened"):
            capture(Path(f"{path}.{label}.png"), "profile-" + label, frames)
        samples = re.findall(r"^Local profile retained VSync 0 sampling (\d+)$", report, re.M)
        if len(samples) != 2 or samples[0] != samples[1]:
            raise SystemExit("Display options did not survive acceptance and cancellation")
        primary = re.findall(r"^Local profile retained primary adapter (.+)$", report, re.M)
        if len(primary) != 2 or primary[0] != primary[1]:
            raise SystemExit("Resolution did not survive acceptance and cancellation")
        # Transfer just Game.prefs. The new window must get its swap interval
        # and sample mode from the saved menu selection before drawing a title.
        with tempfile.TemporaryDirectory(prefix="profile-device-", dir=BUILD) as work:
            new = Path(work)
            prefs = new / saved.relative_to(root)
            prefs.parent.mkdir(parents=True)
            prefs.write_bytes(data)
            restored = launch(new, "stockplay", ["--test-display", new / "screen"],
                              timeout=900, game=game).replace("\r", "")
            packed = int(samples[0])
            swap = f"Physical swap interval 2147483648 samples {packed >> 5} quality {packed & 31}"
            if restored.splitlines().count(swap) != 1 or "Title movie " not in restored:
                raise SystemExit("Player did not apply the saved video options on the next launch")
            if primary[0] == "windowed":
                if "PC display windowed " not in restored:
                    raise SystemExit("Player did not restore a windowed profile")
            else:
                w, h, hz = map(int, primary[0].split(","))
                expected = f"PC display fullscreen {w}x{h} refresh {hz} "
                if expected not in restored or "exclusive 0" not in restored:
                    raise SystemExit(f"Player did not request the saved resolution {primary[0]}")
                capture(new / "screen.display.png", "profile-resolution", set(), size=(w, h))
            report += restored
    (BUILD / ("profile-wave.txt" if campaign else "profile-options.txt")).write_text(report, encoding="utf-8")
    print("Local campaign profile passed" if campaign else "Local options profile passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wave", action="store_true", help="Complete Prime Target and check the next operation")
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="player-profile-", dir=BUILD) as work:
        check(Path(work), args.wave, game=args.game)
