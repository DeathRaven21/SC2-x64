"""Open a local recording through Extras, watch, pause and return to the PC title."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

import check_stockreplay as record
from check_stockframe import BUILD, launch
from check_stockmenu import capture


def seed(folder):
    record.stage(folder)
    (folder / "profile").mkdir()
    record.fixture(folder / "Taken.SC2Replay", b"unrelated")
    name = "Battle.SC2Replay"
    rows = record.launch(folder, "record", name)
    if len(rows) != 485:
        raise SystemExit("The comparison recording ended early")
    data = (folder / name).read_bytes()
    record.verify_wire(data, 2)
    return data


def missing_map(data):
    # Only change the map in the isolated generated recording. The seat
    # records, lengths, seed and 485 complete advances stay intact.
    changed, count = re.subn(rb"/maps/sc2_mp_001/sc2_mp_001\.scmap",
                             b"/maps/SC2_MP_999/SC2_MP_999.scmap", data, flags=re.I)
    if count != 1 or len(changed) != len(data):
        raise SystemExit("Unexpected generated recording map")
    record.verify_wire(changed, 2)
    return changed


def early_recordings(folder):
    record.stage(folder)
    (folder / "profile").mkdir()
    record.fixture(folder / "Taken.SC2Replay", b"unrelated")
    if len(record.launch(folder, "menu", "")) != 100:
        raise SystemExit("Missing menu replay source")
    return {beats: (folder / filename).read_bytes()
            for beats, filename in ((1, "First.SC2Replay"), (9, "Ninth.SC2Replay"))}


def check_early(*, game=False):
    with tempfile.TemporaryDirectory(prefix="early-record-", dir=BUILD) as src:
        selections = early_recordings(Path(src))
    for ticks, data in selections.items():
        with tempfile.TemporaryDirectory(prefix="early-watch-", dir=BUILD) as work:
            root = Path(work)
            file = root / "Battle.SC2Replay"
            record.fixture(file, data)
            path = root / "replay.png"
            log = launch(root, "stockplay", ["--test-replay-menu", path], timeout=1200, game=game)
            for text in (f"Title replay {ticks} ticks", f"Replay player tick {ticks} ",
                         f"replay finished {ticks} beats {ticks} ", "Replay returned to title"):
                if text not in log:
                    raise SystemExit("Missing early replay step " + text)
            if (file.read_bytes() != data or list(root.glob("*.SC2Replay*")) != [file]
                    or list(root.glob("*.sav*")) or re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]", log)):
                raise SystemExit("Unexpected early replay output")
            capture(Path(f"{path}.finished.png"), f"watch-end-{ticks}", set())
            print(f"Early replay held tick {ticks} and returned to title")


def check(root, *, game=False):
    with tempfile.TemporaryDirectory(prefix="record-", dir=BUILD) as src:
        match = seed(Path(src))
    file = root / "Battle.SC2Replay"
    record.fixture(file, match)
    missing = root / "MissingMap.SC2Replay"
    invalid = missing_map(match)
    record.fixture(missing, invalid)
    path = root / "replay.png"
    log = launch(root, "stockplay", ["--test-replay-menu", path], timeout=1200, game=game).replace("\r", "")
    if (file.read_bytes() != match or missing.read_bytes() != invalid
            or set(root.glob("*.SC2Replay*")) != {file, missing} or list(root.glob("*.sav*"))):
        raise SystemExit("Playback changed the recording or saved a game")
    if re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]", log):
        raise SystemExit("Unexpected replay script error")
    start = 0
    for text in ("Menu click rb_extras ", "Menu click rb_replays ", "Missing map kept replay list",
                 "Title replay 485 ticks",
                 "Loading movie ", "Loading complete ",
                 "Replay remapped Tab pause, Ctrl-Tab and Shift-F9 rate controls passed",
                 "Replay menu, pause depth and keypad speed controls passed",
                 "Replay local army followed 0, 1 and 0", "Replay player tick 485 speed 10 focus 0 observer 255",
                 "replay finished 485 beats 485 commands ", "Replay returned to title"):
        pos = log.find(text, start)
        if pos == -1:
            raise SystemExit("Missing replay step " + text)
        start = pos + len(text)
    if log.count("Title movie ") != 2 or log.count("Loading movie ") != 1:
        raise SystemExit("Unexpected return path")
    frames = set()
    for suffix in ("main", "browser", "loading", "loading_motion", "observer", "held",
                   "fast", "followed", "finished", "returned"):
        capture(Path(f"{path}.{suffix}.png"), "watch-" + suffix, frames)
    (BUILD / "stockplayreplay.txt").write_text(log, encoding="utf-8")
    print("Replay browser, observer, pointer and keyboard controls and title return passed")
    check_early(game=game)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="watch-", dir=BUILD) as work:
        check(Path(work), game=args.game)
