"""Check the local saved skirmish manager and PC results in independent processes."""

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
    proc = subprocess.run(
        [BUILD / "port64_stockloadedresults.exe", GAME / "gamedata", mode],
        cwd=root, env=env, stderr=subprocess.STDOUT, stdout=subprocess.PIPE,
        creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=900)
    log = proc.stdout.decode("utf-8", errors="replace")
    print(log, end="", flush=True)
    if (proc.returncode or re.search(r"(?m)^callback |callback_errors [1-9]", log) or
            "released loaded results " + mode not in log):
        raise SystemExit(f"{mode} failed with 0x{proc.returncode & 0xffffffff:08x}")
    return log


def main():
    with tempfile.TemporaryDirectory(prefix="loaded-results-", dir=BUILD) as tmp:
        root = Path(tmp).resolve()
        stage(root)
        (root / "profile").mkdir()
        marker = root / "Taken.SC2Replay"
        with marker.open("xb") as stream:
            stream.write(b"unrelated")
        original = set(root.iterdir())
        saves = {}
        for mode, created in (("save", "Opening.sav"), ("quick", None), ("resave", "Again.sav"),
                              ("victory", None), ("defeat", None), ("bare", "Legacy.sav"), ("legacy", None)):
            log = run(root, mode)
            if mode in ("victory", "defeat", "resave"):
                if "restored rows Player " not in log or " Arnold " not in log:
                    raise SystemExit("Missing restored roster")
            if mode == "defeat" and not re.search(
                    r"restored 190 tick \d+ ended 1 scores 2 cue SC2/MUSIC/MP/Lose", log):
                raise SystemExit("Missing outcome from the second generation")
            if mode == "quick" and "restored 100 tick 100 ended 0 scores 0" not in log:
                raise SystemExit("Missing scoreless exit")
            if created:
                path = root / created
                with path.open("rb") as stream:
                    if stream.read(4) != b"RGMH":
                        raise SystemExit("Invalid private save preamble")
                saves[path] = path.stat().st_mtime_ns, path.stat().st_size
            for path, value in saves.items():
                if (path.stat().st_mtime_ns, path.stat().st_size) != value:
                    raise SystemExit(f"{mode} modified an earlier save")
            if marker.read_bytes() != b"unrelated" or set(root.iterdir()) != original | set(saves):
                raise SystemExit("Unexpected files during loaded result test")
            if list((root / "profile").iterdir()):
                raise SystemExit("Unexpected profile change")
    print("stockloadedresults passed")


if __name__ == "__main__":
    main()
