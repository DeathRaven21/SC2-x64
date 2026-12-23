"""Replay the packed PC HUD in a headless local skirmish with a private profile."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockplayerhud-", dir=executable.parent) as folder:
        root = Path(folder)
        stage(root)
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        result = subprocess.run([executable.resolve(), GAME.resolve() / "gamedata"],
                                cwd=root, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                timeout=900)
        print(result.stdout.decode("utf-8", errors="replace"), end="")
        if result.returncode:
            raise SystemExit(f"stockplayerhud exited with 0x{result.returncode & 0xffffffff:08x}")
        for marker in (
            b"idle builders commander and two engineers wrapped",
            b"selection groups pair selected and excluded",
            b"pause save load restart end and tutorial restriction",
            b"camera keyboard edge drag modal release cinematic and recovery",
            b"camera controller pan zoom and keyboard handoff",
            b"camera reticle center focus foreground and PC handoff",
            b"controller deadlines polls double click hold trigger context and camera",
            b"controller HD SD selection trigger assignments preview and release",
            b"stockplayerhud passed",
            b"finished 80 callback_errors 0 fatal 0",
        ):
            if marker not in result.stdout:
                raise RuntimeError(f"Missing {marker!r}")


if __name__ == "__main__":
    check(BUILD / "port64_stockplayerhud.exe")
