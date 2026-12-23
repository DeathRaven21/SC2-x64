"""Exercise the shipped PC skirmish result scenes in a private, headless match."""

import os
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def run(root, mode):
    env = os.environ.copy()
    for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
        env[key] = str(root / "profile")
    process = subprocess.run(
        [BUILD / "port64_stockskirmishresults.exe", GAME / "gamedata", mode],
        env=env, cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=900,
        creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    log = process.stdout.decode("utf-8", errors="replace")
    print(log, end="", flush=True)
    if process.returncode or re.search(r"(?m)^callback |callback_errors [1-9]", log):
        raise SystemExit(f"{mode} failed with 0x{process.returncode & 0xffffffff:08x}")
    if mode in ("victory", "defeat") and "Ctrl-U restored the stopped summary" not in log:
        raise SystemExit(f"Missing {mode} UI restoration")
    if mode != "play" and "released skirmish results " + mode not in log:
        raise SystemExit("Missing teardown check")
    return log


def main():
    with tempfile.TemporaryDirectory(prefix="results-", dir=BUILD) as folder:
        root = Path(folder).resolve()
        stage(root)
        (root / "profile").mkdir()
        taken = root / "Taken.SC2Replay"
        with taken.open("xb") as f:
            f.write(b"unrelated")
        before = set(root.iterdir())
        for mode in ("quit", "victory", "defeat"):
            log = run(root, mode)
            match = re.search(r"mode \w+ tick (\d+) victory (-?\d+) scores 2 players 2 localWon ([01])", log)
            if not match:
                raise SystemExit("Missing results for both players")
            tick, victory, won = map(int, match.groups())
            saved = root / ("Early.SC2Replay" if mode == "quit" else "Match.SC2Replay")
            if mode == "victory":
                if not won or tick - victory < 150 or saved.exists():
                    raise SystemExit("Controlled victory did not reach the expected result")
            else:
                if not saved.is_file() or won:
                    raise SystemExit("Missing manual replay or incorrect local result")
                if mode == "quit" and not re.search(r"Early\.SC2Replay beats 200 commands [1-9]", log):
                    raise SystemExit("Missing recorded order before quit")
                before.add(saved)
                if mode == "defeat":
                    initial = saved.read_bytes()
                    playback = run(root, "play")
                    if (victory <= 0 or tick - victory < 150 or
                            f"replayed defeat tick {tick} beats {tick+1}" not in playback or
                            saved.read_bytes() != initial):
                        raise SystemExit("Replaying did not preserve the recorded result")
            if taken.read_bytes() != b"unrelated" or set(root.iterdir()) != before:
                raise SystemExit("Unexpected file changes")
    print("stockskirmishresults passed")


if __name__ == "__main__":
    main()
