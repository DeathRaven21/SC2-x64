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


def check(root, *, game=False):
    with tempfile.TemporaryDirectory(prefix="record-", dir=BUILD) as src:
        match = seed(Path(src))
    file = root / "Battle.SC2Replay"
    record.fixture(file, match)
    path = root / "replay.png"
    log = launch(root, "stockplay", ["--test-replay-menu", path], timeout=1200, game=game).replace("\r", "")
    if file.read_bytes() != match or list(root.glob("*.SC2Replay*")) != [file] or list(root.glob("*.sav*")):
        raise SystemExit("Playback changed the recording or saved a game")
    if re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]", log):
        raise SystemExit("Unexpected replay script error")
    start = 0
    for text in ("Menu click rb_extras ", "Menu click rb_replays ", "Title replay 485 ticks",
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


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="watch-", dir=BUILD) as work:
        check(Path(work), game=args.game)
