"""Run the PC tutorial through the real hidden player window and gameplay HUD."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockcampaign import check_rules
from check_stockframe import BUILD, launch
from check_stockmenu import capture, loading


def check(root, complete=False, window=None, game=False):
    path = root / "tutorial.png"
    option = "--test-tutorial-full" if complete else "--test-tutorial"
    size = tuple(window) if window else (1280, 720)
    args = [option, path]
    if window:
        args.extend(["/windowed", *map(str, window)])
    report = launch(root, "stockplay", args, timeout=5400 if complete else 2700, game=game).replace("\r", "")
    if f"Player window {size[0]}x{size[1]}" not in report:
        raise SystemExit("Incorrect tutorial player display mode")
    if re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", report):
        raise SystemExit("Script errors during the tutorial")
    loading(report, "UEF", 3 if complete else 1)
    levels = ["SC2_CA_TUT_01", "SC2_CA_TUT_02", "SC2_CA_U01"]
    check_rules(report, levels if complete else levels[:1])
    events = ("Menu click rb_campaign", "Menu click rb_tutorial",
              "Campaign launch /maps/SC2_CA_TUT_01/SC2_CA_TUT_01.scmap armies 4 sources 1 teams 4",
              "Tutorial lesson 1 tick", "Tutorial pan tick", "Tutorial lesson 2 tick",
              "Tutorial lesson 3 tick", "Tutorial lesson 4 tick", "Tutorial lesson 5 tick",
              "Tutorial first notice retired", "Tutorial commander 0 selected", "transport active", "Tutorial lesson 6 tick", "Tutorial gate tick",
              "Tutorial lesson 7 tick", "Tutorial generator 3 destroyed", "Tutorial lesson 8 tick",
              "Display loss, retry, native reset and restore passed", "Tutorial warehouse captured", "Tutorial lesson 9 tick")
    if complete:
        events += ("Tutorial battle tick", "Tutorial lesson 10 tick", "Tutorial built uub0001",
                   "Tutorial built uub0701", "Tutorial built uub0702", "Tutorial lesson 13 tick",
                   "Tutorial UEF factory exit", "Tutorial UEF factory rally shown", "inherited rally",
                   "Tutorial lesson 14 tick", "Tutorial production complete",
                   "Tutorial victory SC2_CA_TUT_01", "objectives 15", "Tutorial next SC2_CA_TUT_02",
                   "Campaign launch /maps/SC2_CA_TUT_02/", "Tutorial lesson 1 tick",
                   "tutorial budget ULB_RANGE 10 to 7", "Tutorial researched ULB_RANGE",
                   "tutorial budget ULU_ARTILLERY 7 to 4", "Tutorial researched ULU_ARTILLERY",
                   "tutorial budget ULU_ASSAULTBOT 4 to 0", "Tutorial researched ULU_ASSAULTBOT", "Tutorial built uub0801", "Tutorial strategic zoom",
                   "Tutorial victory SC2_CA_TUT_02", "objectives 5", "Tutorial next SC2_CA_U01",
                   "Campaign launch /maps/SC2_CA_U01/", "Campaign movie skipped by Escape", "Campaign move ")
    events += ("Campaign returned to title",)
    start = 0
    for event in events:
        pos = report.find(event, start)
        if pos == -1:
            raise SystemExit("Missing tutorial event " + event)
        start = pos + len(event)
    ticks = [int(tick) for tick in re.findall(r"^Tutorial lesson \d+ tick (\d+)", report, re.M)]
    first = ticks[:-1] if complete else ticks
    if len(first) != (12 if complete else 9) or first != sorted(set(first)):
        raise SystemExit(f"Invalid tutorial sequence {ticks}")
    pics = set()
    for label in ("main", "choices", "loading", "loading_motion", "continue", "pan", "drag", "rotate",
                  "tilt", "zoom", "select", "selected", "move", "group", "attack", "capture",
                  "tanks", "returned"):
        capture(Path(f"{path}.{label}.png"), "tutorial-" + label, pics, size)
    if Path(f"{path}.capture.png").read_bytes() != Path(f"{path}.capture_after.png").read_bytes():
        raise SystemExit("Capture lesson changed across a display reset at the same tick")
    if complete:
        for label in ("platoon", "land", "train", "rally", "modules", "upgraded", "tut1summary",
                      "science", "overview", "tut2summary", "briefing", "portrait", "moved"):
            capture(Path(f"{path}.{label}.png"), "tutorial-" + label, pics, size)
        for phase in ("second", "prime"):
            frames = set()
            for label in ("loading", "loading_motion"):
                capture(Path(f"{path}.{phase}.{label}.png"), f"tutorial-{phase}-{label}", frames, size)
    if list(root.glob("*.sav*")) or list(root.glob("*.SC2Replay*")):
        raise SystemExit("Unexpected save or replay in the tutorial")
    (BUILD / "stockplaytutorial.txt").write_text(report, encoding="utf-8")
    if complete:
        print("Both tutorials, Prime Target and title return passed", ticks)
    else:
        print("Tutorial camera, selection, movement, generators, capture and return passed", ticks)


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    parser.add_argument("--complete", action="store_true", help="Play through both victories into Prime Target")
    parser.add_argument("--windowed", type=int, nargs=2, metavar=("WIDTH", "HEIGHT"),
                        help="Request the PC window size, for example 1280 768")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="tutorial-player-", dir=BUILD) as folder:
        check(Path(folder), args.complete, args.windowed, args.game)
