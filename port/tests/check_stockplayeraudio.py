"""Check the local player with explicit plain PCM banks and no output device."""
import argparse
import ctypes
import os
from pathlib import Path
import re
import tempfile
from unittest.mock import patch

from check_stockframe import BUILD, launch
from check_stockcampaignplay import check_report
from check_stockmenu import loading


def verify(report, campaign):
    report = report.replace("\r", "")
    if report.count("Player audio opened offline events 2730 banks 9") != 1:
        raise RuntimeError("The player must use the device-free event mixer")
    if "Player audio opened XAudio" in report or "Audio unavailable" in report:
        raise RuntimeError("Unexpected audio backend")
    pattern = (r"(?m)^Player audio (\w+) frames (\d+) signal (\d+) active (\d+) "
               r"starts (\d+) missing (\d+) errors (\d+)$")
    reports = re.findall(pattern, report)
    scenes = [row[0] for row in reports]
    wanted = (["title", "loading", "campaign", "title"] if campaign else
              ["title", "loading", "match", "loading", "match", "title", "loading", "match"])
    if scenes != wanted:
        raise RuntimeError(f"Unexpected player audio transitions {scenes}")
    previous = 0
    for name, *values in reports:
        frames, signal, active, starts, missing, errors = map(int, values)
        if missing or errors or starts < previous or active > 100 or signal > frames:
            raise RuntimeError(f"Unexpected playback counters in {name} {values}")
        if not frames or (name in ("title", "loading", "campaign") and not signal):
            raise RuntimeError(f"No mixer output in {name}")
        previous = starts
    if campaign:
        check_report(report, "skip")
        lines = re.findall(r"(?m)^Campaign voice (.+) ready (\d+)$", report)
        if len(lines) != 3 or any(ok != "1" or not path.startswith("SC2/VOC/SC2_CA_U01/") for path, ok in lines):
            raise RuntimeError(f"Missing UEF opening dialogue {lines}")
    else:
        loading(report, "UEF", 3)
        if "Pause mixer verified five categories at 90 percent" not in report:
            raise RuntimeError("Missing audio controls on the pause screen")
        if "Menu resumed tick 30 to 120 move " not in report:
            raise RuntimeError("The player did not finish the resumed match")
        if not any(int(row[2]) for row in reports if row[0] == "match"):
            raise RuntimeError("No audible skirmish samples")
    print("Offline player audio passed", " / ".join(scenes), previous, "starts")


def check(work, campaign, game=False):
    profile = work / "private"
    profile.mkdir()
    env = {key: str(profile) for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP")}
    mode = "--test-campaign" if campaign else "--test-frontend-files"
    with patch.dict(os.environ, env):
        report = launch(work, "stockplay", [mode, work / "player.png"], timeout=2700, game=game)
    verify(report, campaign)


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--banks", type=Path, required=True)
    parser.add_argument("--route", choices=("menu", "campaign", "both"), default="both")
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    with patch.dict(os.environ, {"SC2_PCM_BANKS": str(args.banks.resolve(strict=True))}):
        for campaign in (True, False):
            if args.route == ("menu" if campaign else "campaign"):
                continue
            with tempfile.TemporaryDirectory(prefix="playeraudio-", dir=BUILD) as folder:
                check(Path(folder), campaign, game=args.game)
