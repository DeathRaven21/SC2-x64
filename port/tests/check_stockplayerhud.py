"""Replay the packed PC HUD in a headless local skirmish with a private profile."""
import argparse
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def check(executable, adjustable=False):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockplayerhud-", dir=executable.parent) as folder:
        root = Path(folder)
        stage(root)
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        args = [executable.resolve(), GAME.resolve() / "gamedata"]
        if adjustable:
            args.append("adjustable")
        result = subprocess.run(args, cwd=root, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                timeout=900)
        print(result.stdout.decode("utf-8", errors="replace"), end="")
        if result.returncode:
            raise SystemExit(f"stockplayerhud exited with 0x{result.returncode & 0xffffffff:08x}")
        speed = b"adjustable" if adjustable else b"fixed"
        for marker in (
            b"local " + speed + b" speed, pause remap and nested menu returned to play",
            b"idle builders commander and two engineers wrapped",
            b"Period selected two idle engineers, wrapped, then handled one and zero",
            b"selection groups pair selected and excluded",
            b"pause save load restart end and tutorial restriction",
            b"Shift-M retained two moves and left order mode on the next beat",
            b"camera keyboard edge drag modal release cinematic and recovery",
            b"camera controller pan zoom and keyboard handoff",
            b"Home and Ctrl-Home bindings, held key and focus loss passed",
            b"camera reticle center focus foreground and PC handoff",
            b"controller deadlines polls double click hold trigger context and camera",
            b"controller HD SD selection trigger assignments preview and release",
            b"commander and nuclear warnings queued once with independent cooldowns",
            b"PC minimap default, visibility, profile reload and transient toggle passed",
            b"stockplayerhud passed",
            b"finished 80 callback_errors 0 fatal 0",
        ):
            if marker not in result.stdout:
                raise RuntimeError(f"Missing {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--adjustable", action="store_true", help="Use the PC adjustable-speed setting")
    args = parser.parse_args()
    check(BUILD / "port64_stockplayerhud.exe", args.adjustable)
