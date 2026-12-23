"""Check the two PC mission scenes and research handoff in a private local player."""
import ctypes
import os
import re
import subprocess
import tempfile
from pathlib import Path

from check_skirmish import BUILD, GAME, stage


def main():
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="objective-", dir=BUILD) as folder:
        root = Path(folder)
        stage(root)
        profile = root / "test-profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        run = subprocess.run([BUILD / "port64_stockobjective.exe", GAME.resolve() / "gamedata"],
                             cwd=root, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             creationflags=subprocess.CREATE_NO_WINDOW, stdin=subprocess.DEVNULL, timeout=480)
        report = run.stdout.decode("utf-8", errors="replace")
        print(report, end="")
        if run.returncode:
            raise SystemExit(f"Mission HUD failed with 0x{run.returncode & 0xffffffff:08x}")
        for pattern in (
            r"objective Primary - Locate \(1/3\) status Objective Added: Locate",
            r"research LAND ULB_REGENERATION nodes 24",
            r"objective scene bindings released, texture requests [1-9]\d*",
            r"finished 80 callback_errors 0 fatal 0",
        ):
            if not re.search(r"(?m)^" + pattern, report):
                raise SystemExit(f"Missing {pattern}")


if __name__ == "__main__":
    main()
