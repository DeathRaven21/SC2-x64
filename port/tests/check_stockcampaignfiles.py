"""Round trip through pause, title load, Continue and restart in Prime Target."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockcampaign import check_rules
from check_stockframe import BUILD, launch
from check_stockmenu import capture, loading


def check(root, *, game=False):
    path = root / "checkpoint.png"
    report = launch(root, "stockplay", ["--test-campaign-files", path], timeout=2400, game=game).replace("\r", "")
    loading(report, "UEF", 5)
    check_rules(report, ["SC2_CA_U01"] * 5)
    if re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", report):
        raise SystemExit("Script errors while restoring a campaign")
    slots = re.findall(r"(?m)^Saved ((?:First|Later)_\d+\.sav) tick (\d+)$", report)
    if (len(slots) != 2 or [t for _, t in slots] != ["170", "240"]
            or set(root.glob("*.sav")) != {root / n for n, _ in slots}
            or any(root.glob("*.sav.writing"))):
        raise SystemExit("Expected two published campaign saves")
    for name, _ in slots:
        saved = root / name
        if saved.stat().st_size < 100000:
            raise SystemExit(f"Incomplete save {name}")
        with saved.open("rb") as stream:
            preamble = stream.read(0x2028)
        op = preamble[0x828:].decode("utf-16-le").split("\0", 1)[0]
        if op != "SC2_CA_U01":
            raise SystemExit(f"Unexpected saved operation {op!r}")
    first, last = [n for n, _ in slots]
    events = (
        f"Saved {first} tick 170",
        "Campaign pause load tick 190",
        "Paused options cancelled tick 170 wheel 40 to 40",
        "Campaign file phase 1 tick 170 to 240 commander 0",
        f"Saved {last} tick 240",
        "Menu click rb_loadsavedcampaign ",
        f"Title selected {first}",
        "Campaign file phase 2 tick 170 to 240 commander 0",
        "Menu click rb_continue ",
        f"Title continued {last}",
        "Campaign file phase 3 tick 240 to 260 commander 0",
        "Campaign restarted SC2_CA_U01 at tick 60",
    )
    start = 0
    for event in events:
        pos = report.find(event, start)
        if pos == -1:
            raise SystemExit("Missing or out of order " + event)
        start = pos + len(event)
    restored = re.findall(r"(?m)^Campaign restore SC2_CA_U01 tick (\d+) difficulty 2 skip 1$", report)
    clicks = re.findall(r"(?m)^Restored objective accepts input before paint tick (\d+)$", report)
    if clicks != restored:
        raise SystemExit("Objective input unavailable on the first restored frame")
    if (restored != ["170", "170", "240"] or report.count("Title movie ") != 3
            or report.count("Campaign ready tick 1\n") != 2):
        raise SystemExit("Campaign load repeated the intro or lost mission settings")
    frames = set()
    for suffix in ("save", "pause_load", "restored_objective", "resave", "load",
                   "pause_bindings", "pause_advanced", "pause_sound", "mission_restart", "mission_fresh"):
        capture(Path(f"{path}.{suffix}.png"), "checkpoint-" + suffix, frames)
    for phase in range(5):
        prefix = f"{path}.phase{phase}" if phase else str(path)
        if Path(f"{prefix}.continue.png").is_file() != (phase in (0, 4)):
            raise SystemExit(f"Unexpected player-ready state at phase {phase}")
        pictures = set()
        for suffix in ("loading", "loading_motion"):
            capture(Path(f"{prefix}.{suffix}.png"), f"checkpoint-{phase}-{suffix}", pictures)
    (BUILD / "stockcampaignfiles.txt").write_text(report, encoding="utf-8")
    print("Campaign pause load, second save, title selection, Continue and restart passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="missionfiles-", dir=BUILD) as folder:
        check(Path(folder), game=args.game)
