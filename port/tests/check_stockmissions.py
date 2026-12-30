"""Check campaign operation launches, playable objectives, saves and full openings."""
import argparse
import importlib
import ctypes
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile

from check_dds_archives import BUILD, GAME
from check_stockcampaign import check_rules
import check_campaign_trigger_probe as triggers
from stock_scripts import stock

LEVELS = tuple(f"SC2_CA_{side}0{n}" for side in "UIC" for n in range(1, 7))


def opening_lines(script, catalog, mission_text):
    # The scenario selects dialogue blocks. Each block sends one or
    # more transmissions, with the duration set by ScenarioDialogue.lua.
    section = script.partition("function NIS_OPENING()")[2].partition("\nfunction ")[0]
    section = re.sub(r"--[^\n]*", "", section)
    # The first return ends the NoNIS branch in each stock opening.
    parts = re.split(r"(?m)^[ \t]*return[ \t]*$", section, maxsplit=1)
    if len(parts) != 2:
        raise RuntimeError("Missing cinematic branch")
    section = parts[1]
    blocks = re.findall(r"NIS\.Dialog(?:NoWait)?\(\s*OpDialog\.(\w+)", section)
    # The shipped missiontext.lua substitutes a different movie for one
    # speaker. This override also applies when the original clip exists.
    override = re.search(r"if speakerName == '([^']+)' then\s*"
                         r"movieInfo = '/movies/' \.\. '([^']+)'", mission_text)
    if not blocks or not override:
        raise RuntimeError("Missing opening dialogue or movie override")
    item = re.compile(r"\bspeaker\s*=\s*'([^']+)'.*?\bvid\s*=\s*'([^']+)'\s*,\s*"
                      r"bank\s*=\s*'([^']+)'\s*,\s*cue\s*=\s*'([^']+)'\s*,\s*"
                      r"forced_duration\s*=\s*([\d.]+)", re.DOTALL)
    lines = []
    for name in blocks:
        block = catalog.partition(name + " = {")[2].partition("\n}")[0]
        transmissions = item.findall(block)
        if not transmissions or len(transmissions) != block.count("forced_duration"):
            raise RuntimeError(f"Incomplete dialogue evidence for {name}")
        for speaker, movie, bank, cue, duration in transmissions:
            if speaker == override[1]:
                movie = override[2]
            lines.append((bank + cue, "/movies/" + movie, float(duration)))
    movies = re.findall(r"NIS\.PlayMovie\(\s*'([^']+)'\s*\)", section)
    return lines, movies


def check_intro(level, log, commander, expected):
    opening, paths = expected
    startup = re.search(r"(?m)^startup ready (\d+) objective (\d+) active (\d+)$", log)
    activity = re.search(r"(?m)^opening dialogue (\d+) camera (\d+) movies (\d+) voices (\d+) ", log)
    complete = re.search(r"(?m)^intro complete tick (\d+) objectives (\d+)$", log)
    if not startup or not activity or not complete or "stockmissions intro passed" not in log:
        raise RuntimeError(f"Missing opening for {level}")
    ready, objective, active = map(int, startup.groups())
    first, requests, movies, voices = map(int, activity.groups())
    tick, objectives = map(int, complete.groups())
    if not (0 < ready < first <= active and requests and objectives and tick >= max(objective, active) + 80):
        raise RuntimeError(f"Incomplete transition to play for {level}")
    actual = re.findall(r"(?m)^cinematic (.+)$", log)
    if paths != actual or len(actual) != movies or f"commander {commander} entity " not in log:
        raise RuntimeError(f"Missing commander or unexpected movie state for {level}")
    if not re.search(r"(?m)^panel Primary - .+$", log):
        raise RuntimeError(f"Missing objective panel for {level}")
    # The next gameplay conversation can start before the sample ends.
    dialog = re.findall(r"(?m)^dialogue (\d+) ([\d.]+) (\S+) (.+)$", log)
    if len(dialog) != voices or voices < len(opening) or int(dialog[0][0]) != first:
        raise RuntimeError(f"Unexpected transmission count for {level}")
    for n, ((cue, path, seconds), (_, duration, key, clip)) in enumerate(zip(opening, dialog), 1):
        if cue != key or path != clip or abs(seconds - float(duration)) > .001:
            raise RuntimeError(f"{level} line {n} expected {cue} {path} {seconds}, got {key} {clip} {duration}")
    print(f"Verified {level} intro through tick {tick}, {len(opening)} opening lines", flush=True)


def evidence(level, intro=False):
    with zipfile.ZipFile(io.BytesIO(stock("uncompiled_lua.old"))) as archive:
        entries = {name.lower(): name for name in archive.namelist()}
        def source(suffix):
            name = f"uncompiled/maps/{level}/{level}_{suffix}.lua"
            return archive.read(entries[name.lower()]).decode("utf-8", "replace").replace("\r", "")
        scenario = source("scenario")
        strings = source("OpStrings")
        mission = source("script")
        units = source("save")
        expected = None
        if intro:
            mission_text = archive.read(entries["uncompiled/lua/ui/game/missiontext.lua"])
            expected = opening_lines(source("OpNIS"), source("OpDialog"), mission_text.decode("utf-8", "replace"))
        if level == "SC2_CA_C06":
            opening = source("OpNIS")
            ability = archive.read(entries["uncompiled/abilities/escapepod_ability.lua"])
            sync = archive.read(entries["uncompiled/lua/usersync.lua"])
            if ('platoon:UseAbility("escapepod")' not in opening or
                    "ScenarioInfo.GuardianACUs" not in opening or
                    b"Sync.SetSelection = {headUnit:GetEntityId()}" not in ability or
                    b"local unit = GetUnitById(id)" not in sync or b"unit:GetArmy()" not in sync):
                raise RuntimeError("Changed C06 escape pod scripts")
    path = f"/maps/{level}/{level}.scmap"
    roster = re.search(r"armies\s*=\s*\{([^}]+)\}", scenario)
    key = f"{level[-3:]}_M1_obj10_NAME"
    title = re.search(rf"{key}\s*=\s*['\"](<LOC SCENARIO_\d+>)", strings)
    commander = re.search(r"'PLAYER_CDR'\]\s*=\s*\{\s*type\s*=\s*'(\w+)'", units)
    if path not in scenario or not roster or not title or key not in mission or not commander:
        raise RuntimeError(f"Missing scenario evidence for {level}")
    return len(re.findall(r"ARMY_", roster[1])), title[1], commander[1], expected


def check_samples(log, different):
    """Each reload must reproduce every saved unit before any new orders or motion."""
    phases = ["save", "continuous", "restore", "resumed"]
    checks = ["restore", "continuation"]
    if different:
        phases.extend(["restore", "repeated"])
        checks.extend(["restore", "repeat"])
    samples = re.findall(r"^(save|continuous|restore|resumed|repeated) tick (\d+) units (\d+) ", log, re.M)
    rows = re.findall(
        r"^compare (\w+) tick (\d+) shared (\d+) missing (\d+) extra (\d+) "
        r"blueprint (\d+) position (\d+) health (\d+) state (\d+) objectives ([01])$", log, re.M)
    if [s[0] for s in samples] != phases or [r[0] for r in rows] != checks:
        raise RuntimeError("Missing campaign snapshot or unit comparison")
    saved, continuous, restored, resumed = samples[:4]
    pairs = [(saved, restored), (continuous, resumed)]
    if different:
        pairs.extend([(saved, samples[4]), (resumed, samples[5])])
    for (label, tick, common, *changes), (before, after) in zip(rows, pairs):
        shared = int(common)
        missing, extra, *fields = map(int, changes)
        if (not shared or before[1] != tick or after[1] != tick
                or shared + missing != int(before[2]) or shared + extra != int(after[2])
                or max(fields) > shared):
            raise RuntimeError(f"Inconsistent {label} unit counts at tick {tick}")
        mismatch = missing or extra or any(fields)
        if bool(mismatch) != (different and label == "continuation"):
            raise RuntimeError(f"Unexpected {label} comparison at tick {tick}")


def stage_restore(root, archive, reference):
    from check_campaign_restore_probe import dialogue
    from check_reload_probe import events

    text = reference.read_text(encoding="utf-8-sig", errors="replace")
    setup = events(text, "SC2LAB")
    if not setup or len(setup[0]) != 2 or setup[0][0] != "LOAD":
        raise ValueError("Missing PC campaign load")
    rows, replies = dialogue(text, int(setup[0][1]))
    if not rows:
        raise ValueError("The PC reference needs the campaign dialogue observer")
    with archive.open("rb") as src, (root / "mission.sav").open("xb") as dst:
        shutil.copyfileobj(src, dst)
    script = Path(__file__).with_name("probes") / "team_restore.lua"
    shutil.copyfile(script, root / "team_restore.lua")
    with (root / "replies.txt").open("x", encoding="ascii") as out:
        for tick, number in replies:
            print(tick, number, file=out)
    return text


OBSERVERS = {
    "outpost": ("SC2_CA_U02", "complete the gunship and structure goals before the second wave on U02"),
    "takeover": ("SC2_CA_U04", "interrupt a gantry transfer and retake all six buildings on U04"),
    "silos": ("SC2_CA_U05", "follow the evacuation and trigger both silo losses on U05"),
    "relays": ("SC2_CA_U06", "rescue the allied base and check all three relay timers on U06"),
    "blockade": ("SC2_CA_I01", "check the blockade warning and last ship on I01"),
    "kraken": ("SC2_CA_U03", "trace a moving Kraken on U03 through the tick after death"),
    "landing": ("SC2_CA_I02", "trace the I02 opening attack, objective counters and research award"),
    "colossus": ("SC2_CA_I02", "trace the controlled I02 factory and base transfer triggers"),
    "teleport": ("SC2_CA_I03", "track I03 commander teleports and charges while under fire"),
    "cannon": ("SC2_CA_I04", "follow the surviving I04 commander and the first unit cannon volley"),
    "temple": ("SC2_CA_I05", "compare I05 Space Temple capture and the research award"),
    "maddox": ("SC2_CA_I06", "trace I06 commander deaths, Bot Lord and protection of Maddox"),
    "brain": ("SC2_CA_C01", "check Cybran shield construction and the C01 research award"),
    "rogue": ("SC2_CA_C02", "check Rogue Engineer ownership and the Master Thief reward in C02"),
    "station": ("SC2_CA_C03", "compare the C03 opening wave, station damage and reinforcements"),
    "soul": ("SC2_CA_C04", "verify the C04 Sultan of Soul active-unit threshold and research award"),
    "carrier": ("SC2_CA_C05", "check the three C05 carrier patrols and their stored aircraft"),
    "coil": ("SC2_CA_C06", "check the C06 coils, Gauge's protection and the final victory"),
}


def check(executable, level, strict=False, intro=False, restore=None, observer=None, movie_log=None, difficulty=2):
    executable = executable.resolve()
    armies, title, commander, expected = evidence(level, intro)
    with tempfile.TemporaryDirectory(prefix=f"stockmissions-{level}-", dir=executable.parent) as folder:
        root = Path(folder)
        profile = root / "profile"
        profile.mkdir()
        (root / "data").mkdir()
        for name in ("bp.scd", "lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        env["PATH"] = str(BUILD) + os.pathsep + env["PATH"]
        command = [executable, GAME / "gamedata", level]
        if restore:
            pc = stage_restore(root, *restore)
            command.extend(["--checkpoint", "mission.sav", "replies.txt"])
        elif observer:
            if observer not in OBSERVERS or OBSERVERS[observer][0] != level:
                raise ValueError("Unknown observer for this mission")
            name = "campaign_triggers.lua" if observer in triggers.CASES else observer + ".lua"
            probe = Path(__file__).parent / "probes" / name
            if movie_log:
                if observer != "coil":
                    raise ValueError("Movie timing requires --coil")
                from check_coil_probe import finish_ticks
                # Only validated integers enter the test script.
                ticks = finish_ticks(movie_log.read_bytes().decode("utf-8-sig", "replace"))
                times = ",".join(map(str, ticks))
                (root / name).write_text(f"local SC2_FILM_TICKS={{{times}}}\n" +
                                         probe.read_text(encoding="utf-8"), encoding="utf-8")
            else:
                shutil.copyfile(probe, root / name)
            command.append("--" + observer)
        elif intro:
            command.append("--intro")
        elif difficulty != 2:
            command.extend(["--difficulty", str(difficulty)])
        run = subprocess.run(
            command, cwd=root, env=env,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=subprocess.CREATE_NO_WINDOW, timeout=1800)
        log = run.stdout.decode("utf-8", errors="replace").replace("\r", "")
        if restore:
            if run.returncode:
                raise RuntimeError("Campaign checkpoint failed " + log[-500:])
            from check_campaign_restore_probe import compare
            report = compare(pc, log)
            print(json.dumps(report, indent=2))
            if report["status"] != "match" or report["operation"] != level:
                raise RuntimeError("Campaign checkpoint differs from the PC reference")
            return False
        print(log, end="", flush=True)
        if run.returncode or re.search(r"callback_errors [1-9]|fatal [1-9]", log):
            raise RuntimeError(f"{level} failed with 0x{run.returncode & 0xffffffff:08x}")
        if observer:
            if observer in triggers.CASES:
                triggers.observations(log, name=observer, require_clock=True)
            else:
                observations = importlib.import_module(f"check_{observer}_probe").observations
                observations(log)
            return False
        # Require the selected and effective rules on every launch, including
        # each retry that checks deterministic continuation of the same save.
        starts = 1 if intro else 2 + int("continuation differs, repeated load matched" in log)
        check_rules(log, [level] * starts)
        callbacks = re.findall(r"(?m)^callback .+$", log)
        # C06 orders the enemy Guardians to eject even with the intro skipped.
        # The last escape pod's raw ID is unavailable to the player's UI.
        if level == "SC2_CA_C06":
            warning = r"callback OnSync .*UserSync\.lua:351: attempt to call method 'GetArmy' \(a nil value\)"
            hidden = re.findall(r"(?m)^unavailable enemy escape pod (\d+) tick (\d+)$", log)
            if len(callbacks) != 1 or not re.fullmatch(warning, callbacks[0]) or len(hidden) != 1:
                raise RuntimeError(f"Unexpected escape pod callback for {level}")
        elif callbacks:
            raise RuntimeError(f"Unexpected script callback for {level}")
        settings = f"armies {armies} difficulty {difficulty} skip {int(not intro)}"
        if intro:
            if f"new {level} tick 0 {settings}" not in log or list(root.glob("*.sav*")):
                raise RuntimeError(f"Unexpected intro settings or checkpoint for {level}")
            check_intro(level, log, commander, expected)
            return False
        if f"new {level} tick 0 {settings}" not in log or f"loaded {level} tick " not in log:
            raise RuntimeError(f"Unexpected roster or settings for {level}")
        different = "continuation differs, repeated load matched" in log
        check_samples(log, different)
        loads = 2 if different else 1
        if log.count(f"commander {commander} entity ") != 2 * (1 + loads):
            raise RuntimeError(f"Wrong player commander for {level}")
        if f"primary {title}" not in log or "stockmissions passed" not in log:
            raise RuntimeError(f"Missing primary objective or completion for {level}")
        panels = re.findall(r"(?m)^panel (.+)$", log)
        if len(panels) != 1 + loads or len(set(panels)) != 1:
            raise RuntimeError(f"Objective panel changed on reload for {level}")
        ticks = dict(re.findall(r"(?m)^(save|continuous|restore|resumed) tick (\d+) ", log))
        if (len(ticks) != 4 or ticks["save"] != ticks["restore"] or
                ticks["continuous"] != ticks["resumed"] or int(ticks["resumed"]) - int(ticks["save"]) != 70):
            raise RuntimeError(f"Wrong checkpoint interval for {level}")
        if log.count(f"loaded {level} tick {ticks['save']} {settings}") != loads:
            raise RuntimeError(f"Operation metadata changed for {level}")
        if different and f"repeated tick {ticks['resumed']} " not in log:
            raise RuntimeError(f"Missing repeated run for {level}")
        if level == "SC2_CA_I02" and difficulty == 2:
            landing = re.findall(r"(?m)^landing (\w+) 45/45 tick (\d+)$", log)
            phases = ["continuous", "resumed"] + (["repeated"] if different else [])
            if ([phase for phase, _ in landing] != phases or
                    any(not int(ticks["continuous"]) < int(tick) <= 2400 for _, tick in landing) or
                    (different and landing[1][1] != landing[2][1])):
                raise RuntimeError("Incomplete or inconsistent landing defense")
            # The award joins normal production in GiveResource. The army consumes
            # the pending income on its next tick. Sample either side of both steps.
            grants = re.findall(r"(?m)^grant (\d+) tick (\d+) queued (\S+) stored (\S+) income (\S+)$", log)
            clocks = [(str(d), str(int(end) + d)) for _, end in landing for d in range(71, 75)]
            if [row[:2] for row in grants] != clocks:
                raise RuntimeError("Missing landing research samples")
            for i in range(0, len(grants), 4):
                samples = [tuple(map(float, row[2:])) for row in grants[i:i+4]]
                base = samples[0][0]
                for d, (queued, stored, income) in enumerate(samples):
                    if not (0 <= base < 1 and abs(queued - base - (5 if d == 1 else 0)) < 1e-4
                            and abs(income - base - (5 if d == 2 else 0)) < 1e-4
                            and (not d or abs(stored - samples[d-1][1] - income) < 1e-4)):
                        raise RuntimeError("Landing research reward changed or credited out of order")
        slot = root / "mission.sav"
        if list(root.glob("*.sav*")) != [slot] or slot.stat().st_size <= 0x2028:
            raise RuntimeError(f"Checkpoint not published for {level}")
        with slot.open("rb") as stream:
            preamble = stream.read(0x2028)
        label = preamble[40 + 2 * 0x400:].decode("utf-16-le").split("\0", 1)[0]
        if label != level:
            raise RuntimeError(f"Wrong operation title {label!r} for {level}")
        if different:
            print(f"{level} differed from continuous play, both reloads matched", flush=True)
            if strict:
                raise RuntimeError(f"Uninterrupted comparison failed for {level}")
        print(f"Verified {label} {ticks['save']} to {ticks['resumed']} {slot.stat().st_size} bytes", flush=True)
        return different


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    scope = parser.add_mutually_exclusive_group()
    scope.add_argument("--mission", choices=LEVELS, action="append", type=str.upper)
    scope.add_argument("--all", action="store_true", help="also include the opening mission of each faction")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--difficulty", type=int, choices=(1, 2, 3), default=2,
                      help="use the menu to select Easy (1), Normal (2) or Hard (3) before saving and reloading")
    mode.add_argument("--intro", action="store_true",
                      help="play and verify the full opening instead of testing a checkpoint")
    mode.add_argument("--restore", nargs=2, type=Path, metavar=("SAVE", "PC_LOG"),
                      help="compare a private checkpoint and recorded PC dialogue in one --mission")
    for name, (_, description) in OBSERVERS.items():
        mode.add_argument("--" + name, action="store_const", dest="observer", const=name, help=description)
    mode.add_argument("--strict-continuation", action="store_true",
                      help="also fail if unit states or objectives differ from uninterrupted play")
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockmissions.exe")
    parser.add_argument("--movie-log", type=Path, metavar="PC_LOG",
                        help="use the three recorded PC movie completion ticks with --coil")
    args = parser.parse_args()
    if args.movie_log and args.observer != "coil":
        parser.error("--movie-log requires --coil")
    if args.observer:
        observer = args.observer
        level = OBSERVERS[observer][0]
        if args.all or args.mission not in (None, [level]):
            parser.error(f"--{observer} only supports {level}")
        check(args.executable, level, observer=observer, movie_log=args.movie_log)
        raise SystemExit(0)
    if args.restore:
        if not args.mission or len(args.mission) != 1:
            parser.error("--restore requires one --mission")
        check(args.executable, args.mission[0], restore=args.restore)
        raise SystemExit(0)
    levels = args.mission or [level for level in LEVELS if args.all or not level.endswith("01")]
    changed = [level for level in levels if check(args.executable, level, args.strict_continuation, args.intro,
                                                  difficulty=args.difficulty)]
    if args.intro:
        print(f"Verified {len(levels)} complete openings")
    else:
        print(f"Restored {len(levels)} operations, {len(levels)-len(changed)} matched continuous play")
    if changed:
        print("Replayed differences in " + ", ".join(changed))
