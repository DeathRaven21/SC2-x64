"""Run the stock PC ping actions and world indicators in an isolated local match."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockping-", dir=executable.parent) as folder:
        root = Path(folder)
        stage(root)
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        result = subprocess.run([executable.resolve(), GAME.resolve() / "gamedata"],
                                cwd=root, env=env, stdin=subprocess.DEVNULL,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                timeout=900, creationflags=subprocess.CREATE_NO_WINDOW)
        print(result.stdout.decode("utf-8", errors="replace"), end="")
        if result.returncode:
            raise SystemExit(f"stockping exited with 0x{result.returncode & 0xffffffff:08x}")
        for marker in (
            b"player bitmap file and missing fallback passed",
            b"tick 11 ping alert yellow alert_marker",
            b"sim mesh and shared lock passed",
            b"countdown and tactical overlay tick once",
            b"yellow ring, visibility and native atlas upload passed",
            b"edge arrow and glow, cancel and click passed",
            b"tick 26 ping move blue move",
            b"tick 39 ping attack red attack_marker",
            b"move and attack meshes and rings passed",
            b"atlas ownership after controls expire passed",
            b"all transient controls and ping meshes cleared",
            b"stockping passed",
            b"finished 145 callback_errors 0 fatal 0",
        ):
            if marker not in result.stdout:
                raise RuntimeError(f"Missing {marker!r}")


if __name__ == "__main__":
    check(BUILD / "port64_stockping.exe")
