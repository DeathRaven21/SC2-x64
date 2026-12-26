"""Check the PC campaign menu, UEF opening, live combat and return to title.

Uses the supplied local archives and a hidden window. No profile or campaign
save is created outside the temporary test directory.
"""
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockcampaign import check_rules
from check_stockframe import BUILD, launch
from check_stockmenu import capture, loading


def check_victory(report):
    stages = (
        r"Courtyard result first 170 complete 2668 at tick (\d+)",
        r"Research objective assigned tick (\d+)",
        r"Campaign research LAND 11 points 24 nodes tick (\d+)",
        r"Campaign confirmed range and artillery tick (\d+)",
        r"Campaign PIP (\d+) /movies/U1_REINF_020_SD_0010",
        r"Campaign PIP (\d+) /movies/U1_NIS_REV_EN_010_CM_0020",
        r"Second attack tick (\d+)",
        r"Defense group 40 units at tick (\d+) commander 0",
        r"Experimental attack (\d+) \(1/2\) incomplete",
        r"Experimental attack (\d+) \(2/2\) complete",
        r"Campaign PIP (\d+) /movies/U1_NIS_VICTORY_010_CM_0010",
        r"Mission final tick (\d+) stopped \d ended 1 victory 1 dialog 1",
    )
    ticks = []
    for stage in stages:
        match = re.search("^" + stage, report, re.M)
        if not match:
            raise SystemExit(f"Missing Prime Target stage {stage}")
        ticks.append(int(match[1]))
    if ticks != sorted(set(ticks)) or "Sim stack tick " in report:
        raise SystemExit("Out-of-order mission sequence or unbalanced Lua stack")
    # x64 regression for the hidden 1280x720 Normal run with CampaignBranch.
    # Opening at 41 earns Survivor. After the first experimental falls,
    # select the surviving land units again and intercept the second.
    expected = [2688, 3247, 3287, 3322, 3867, 4217, 4353, 4398, 5275, 6833, 6851, 7165]
    if ticks != expected or not re.search(r"^Summary label_score 11733$", report, re.M):
        raise SystemExit(f"Prime Target seed 1234 changed stage ticks or score. Ticks {ticks}")
    for marker in (
        "Survivor  complete",
        "Defensive Position  complete",
        "Research Technology (1/1) complete",
        "Experimental Invasion (0/2) incomplete",
        "Second wave Lua depth 0",
        "Defense move to 573.0 478.0 on screen 839.6 148.0",
        "Campaign pose 1280 720 547.5 110.031227 507.5 149.999924 3.14159274 1.16354704",
        "Campaign order tick 41 type 4 target 538.473877 110.031242 507.50061",
        "Defense orders 40",
        "Intercept orders 33",
        "Defense strategic marker 40 at ",
        "Result notice Operation completed",
        "Result action b_1_1 hit b_1_1",
        "Summary movie /movies/UEF_Campaign 1024x256 visible 1",
        "Summary label_title OPERATION: Prime Target",
        "Summary label_difficulty DIFFICULTY: NORMAL",
        "Summary obj_1_label Sneak Attack",
        "Summary obj_2_label Survivor",
        "Summary obj_3_label Defensive Position",
        "Summary obj_4_label Research Technology",
        "Summary obj_5_label Experimental Invasion",
        "Next operation 1 SC2_CA_U02",
        "Result action btn_nextop hit btn_nextop",
        "Campaign launch /maps/SC2_CA_U02/SC2_CA_U02.scmap armies 3 sources 1 teams 3 difficulty 2 skip 1",
        "/movies/U2_NIS_OP_020_CR_0010.sfd",
    ):
        if marker not in report:
            raise SystemExit(f"Campaign progression missing {marker}")
    # Skipping the briefing still boards, warps and unloads the transport.
    # The first two events occur before the player finishes startup at tick 10.
    defense = set()
    for name, tick, count, target in (
        ("Defense", 4398, 40, "573.042603 110.023438 478.007538"),
        ("Intercept", 5275, 33, "602.955505 110.055832 471.072968"),
    ):
        rows = re.findall(rf"^{name} unit (\d+) tick (\d+) type (\d+) target (.+)$", report, re.M)
        ids = {int(row[0]) for row in rows}
        if (len(ids) != count or len(rows) != count or 0 in ids
                or any((int(t), kind, p) != (tick, "4", target) for _, t, kind, p in rows)
                or defense and not ids.issubset(defense)):
            raise SystemExit(f"Incorrect {name} group, order or destination")
        defense = ids
    arrival = [line for line in report.splitlines()
               if line.startswith(("Off Base ", "Next mission player "))]
    if arrival != [
        "Off Base pickup tick 2 carrier 1 commander 0",
        "Off Base unload tick 4 at 414.50 601.50",
        "Off Base form up tick 71 at 400.30 591.99",
        "Next mission player SC2_CA_U02 tick 71 <LOC SCENARIO_0428>Look to the Skies",
    ]:
        raise SystemExit(f"Incorrect Off Base transport sequence {arrival}")
    if (not re.search(r"^Summary label_score [1-9]\d*$", report, re.M)
            or not re.search(r"^Summary label_time Elapsed Time > \d\d:\d\d:\d\d$", report, re.M)
            or re.search(r"^Summary .*<LOC ", report, re.M)
            or report.count("Campaign ready tick 1\n") != 2):
        raise SystemExit("Incorrect score, localization or next mission loading")


def check_report(report, route):
    skip = route in ("skip", "combat", "wave")
    launches = 2 if route == "wave" else 1
    loading(report, "UEF", launches)
    if re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", report):
        raise SystemExit(f"Script errors during the {route} campaign run")
    check_rules(report, ["SC2_CA_U01", "SC2_CA_U02"][:launches])
    seeds = re.findall(r"^Campaign test seed (\d+)$", report, re.M)
    if seeds != ["1234"] * launches:
        raise SystemExit(f"Unexpected test seeds for {route} {seeds}")
    if route == "wave":
        check_victory(report)
    for marker in (
        "Menu click rb_campaign ",
        "Menu click rb_selectcampaign ",
        "Campaign mission SC2_CA_U01 title Prime Target difficulty 2 skip 0",
        "Campaign preview /movies/UEF_Campaign 1024x256 1420 frames 29.970 fps",
        "Menu click btn_launch ",
        "Campaign launch /maps/SC2_CA_U01/SC2_CA_U01.scmap armies 4 sources 1 teams 4 "
        f"difficulty 2 skip {int(skip)}",
        "Campaign ready tick 1",
        "Campaign player SC2_CA_U01 tick 10 commander 0 ",
        "loaded 1 active 1 locked 0 movie 0 paused 0 stopped 0 dialog 0",
        "Campaign objective Primary - Sneak Attack (0/25)",
        "Campaign selected commander 0,",
        "Campaign returned to title",
    ):
        if marker not in report:
            raise SystemExit(f"{route} missing {marker}")
    if (report.count("Menu click btn_difficulty ") != 3
            or report.count("Menu click skip_nis_button ") != int(skip)
            or report.count("Title movie ") != 2
            or report.count("Campaign movie skipped by Escape") != int(route == "escape")):
        raise SystemExit(f"Wrong campaign menu sequence for {route}")
    transmissions = re.findall(r"^Campaign PIP (\d+) (\S+) (\S+) (.+)$", report, re.M)
    if route in ("combat", "wave"):
        progress = [(int(t), int(n), state) for t, n, state in re.findall(
            r"^Courtyard tick (\d+) \((\d+)/25\) (\w+) objectives ", report, re.M)]
        result = re.search(r"Courtyard result first (\d+) complete (\d+) at tick (\d+)", report)
        counts = [n for _, n, _ in progress]
        if (not result or not counts or counts[0] != 0 or counts[-1] != 25
                or counts != sorted(counts) or len(set(counts)) < 3
                or any((state == "complete") != (n == 25) for _, n, state in progress)
                or int(result[1]) != next(t for t, n, _ in progress if n > 0)
                or int(result[2]) != next(t for t, n, _ in progress if n == 25)
                or int(result[3]) <= int(result[2])
                or "/movies/U1_M1_obj10_COMP_CM_0010.sfd" not in report):
            raise SystemExit("The first attack did not reach 25/25 and the next objective")
        transmissions = transmissions[:3]
    layers = re.search(r"Campaign cinematic layers (\d+) top ([\d.]+)", report)
    if skip:
        if layers:
            raise SystemExit("Unexpected opening bars with Skip Briefing")
    elif not layers or int(layers[1]) != 2 or abs(float(layers[2]) - 86.74) > 0.01:
        raise SystemExit("Missing or incorrectly sized cinematic bars")
    portrait = ("U1_NIS_OP_010_CM_0020.sfd", "Dominic Maddox", 51) if skip else (
        "U1_NIS_OPENING_010_SD_0010.sfd", "Sergeant Daxil", 39)
    path, speaker, frames = portrait
    if (len(transmissions) != (3 if skip else 13)
            or transmissions[0][1] != "/movies/" + path
            or transmissions[0][3] != speaker
            or not transmissions[-1][1].endswith("/U1_NIS_OP_END_CM_0010.sfd")
            or not all(float(row[2]) > 0 for row in transmissions)
            or f"Campaign portrait /movies/{path} 192x192 {frames} frames" not in report):
        raise SystemExit(f"Missing or incorrect campaign dialogue for {route}")
    times = [int(row[0]) for row in transmissions]
    if times != sorted(set(times)):
        raise SystemExit(f"Out-of-order dialogue for {route}")
    camera = re.search(r"Campaign camera ([-\d.]+) ([-\d.]+) distance ([\d.]+) movie frames (\d+)", report)
    if (not camera or abs(float(camera[1]) - 547.5) > 2
            or abs(float(camera[2]) - 508) > 2 or abs(float(camera[3]) - 150) > 1):
        raise SystemExit(f"Camera did not return to the commander for {route}")
    advances = int(camera[4])
    # An advance waits for the next visible upload. The initial texture
    # and occasional multi-frame uploads are outside this counter.
    if not (advances == 0 if skip else advances == 60 if route == "escape" else advances >= 5300):
        raise SystemExit(f"Wrong movie path for {route}")
    ready = re.search(r"Campaign input tick (\d+)", report)
    moved = re.search(r"Campaign move ([\d.]+) remaining ([\d.]+) tick (\d+)", report)
    if (not ready or not moved or int(moved[3]) <= int(ready[1]) or float(moved[1]) < 6
            or float(moved[2]) >= 2 or (int(ready[1]) < 500) != skip):
        raise SystemExit(f"Campaign movement or timing check failed for {route}")


def check(work, route):
    path = work / "campaign.png"
    option = "--test-campaign" + ("" if route == "skip" else "-" + route)
    report = launch(work, "stockplay", [option, path], timeout=1200).replace("\r", "")
    check_report(report, route)
    if list(work.glob("*.sav*")):
        raise SystemExit("Unexpected campaign save")
    pictures = set()
    for name in ("main", "campaign", "campaign_motion", "start", "loading", "loading_motion",
                 "continue", "portrait", "game", "objective", "selected", "moved", "end", "returned"):
        image = path if name == "game" else Path(f"{path}.{name}.png")
        capture(image, f"campaign-{route}-{name}", pictures)
    briefing = Path(f"{path}.briefing.png")
    if route == "wave":
        for suffix in ("research", "demolisher", "reveal", "second", "defense", "strategic", "firstmegalith",
                       "result", "summary", "next",
                       "next.loading", "next.loading_motion", "next.continue"):
            capture(Path(f"{path}.{suffix}.png"), f"campaign-{route}-{suffix}", pictures)
    if route in ("combat", "wave"):
        for suffix in ("progress", "cleared", "interlude"):
            capture(Path(f"{path}.{suffix}.png"), f"campaign-{route}-{suffix}", pictures)
    if route in ("intro", "escape"):
        capture(briefing, f"campaign-{route}-briefing", pictures)
    elif briefing.exists():
        raise SystemExit("Skip Briefing still opened the movie")
    (BUILD / f"campaign-{route}.txt").write_text(report, encoding="utf-8")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    for mode in ("skip", "combat", "escape", "intro", "wave"):
        with tempfile.TemporaryDirectory(prefix="mission-", dir=BUILD) as root:
            check(Path(root), mode)
    print("UEF opening, combat, research, victory, next operation and return passed")
