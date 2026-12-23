"""Drive the native skirmish win and loss notices without a desktop or audio device."""

import os
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def main():
    with tempfile.TemporaryDirectory(prefix="result-notice-", dir=BUILD) as tmp:
        root = Path(tmp).resolve()
        stage(root)
        (root / "profile").mkdir()
        before = set(root.iterdir())
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(root / "profile")
        for mode, cue in (("victory", "Win"), ("defeat", "Lose")):
            proc = subprocess.run(
                [BUILD / "port64_stockresultnotice.exe", GAME / "gamedata", mode],
                cwd=root, env=env, stderr=subprocess.STDOUT, stdout=subprocess.PIPE,
                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=600)
            log = proc.stdout.decode("utf-8", errors="replace")
            print(log, end="", flush=True)
            if (proc.returncode or re.search(r"(?m)^callback |callback_errors [1-9]", log) or
                    "released game result notice" not in log or
                    "labels 2 music SC2/MUSIC/MP/" + cue not in log):
                raise SystemExit(f"{mode} result notification failed with 0x{proc.returncode & 0xffffffff:08x}")
            if set(root.iterdir()) != before or list((root / "profile").iterdir()):
                raise SystemExit("Unexpected files after notification")
    print("stockresultnotice passed")


if __name__ == "__main__":
    main()
