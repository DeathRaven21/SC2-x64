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
        choices = re.findall(r"^Local lobby (selected|reopened) map (\S+) victory (\S+)$", report, re.M)
        if ([x[0] for x in choices] != ["selected", "reopened"] or choices[0][1:] != choices[1][1:]
                or b"LastScenario" not in data or b"Victory" not in data):
            raise SystemExit("Lobby map and victory rule did not survive closing the title")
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
            # Reopen the same data under an existing named profile. Neither
            # startup nor an options refresh should replace it with Default.
            renamed = re.sub(rb"(?m)^(\s*)Name = 'Default'", rb"\1Name = 'Test Pilot'", data)
            renamed = renamed.replace(b"NetName = 'Default'", b"NetName = 'Pilot'")
            renamed = renamed.replace(b"SteamId = '0'", b"SteamId = '1234567'")
            if not all(field in renamed for field in (b"Name = 'Test Pilot'", b"NetName = 'Pilot'",
                                                       b"SteamId = '1234567'")):
                raise SystemExit("Could not prepare the named profile test")
            prefs.write_bytes(renamed)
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
            reopened = prefs.read_bytes()
            names = re.findall(rb"(?m)^\s*Name = '([^']*)'", reopened)
            if (names != [b"Test Pilot"] or not re.search(rb"(?m)^\s*current = 1\b", reopened)
                    or b"NetName = 'Pilot'" not in reopened or b"SteamId = '1234567'" not in reopened):
                raise SystemExit("Opening the title changed the active player profile")
            if (f"antialiasing = {packed}".encode() not in reopened or b"vsync = 0" not in reopened
                    or b"wheel_sensitivity = 45" not in reopened or b"tooltips = false" not in reopened):
                raise SystemExit("The named profile lost its saved options")
            report += restored
            print("Reopened the named profile without changing its identity")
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
