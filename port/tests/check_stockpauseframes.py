"""Exercise stock local paused frames with private recordings and a private save."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockpauseframes-", dir=executable.parent) as folder:
        root = Path(folder)
        stage(root)
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)

        def run(mode, *markers):
            proc = subprocess.run([executable.resolve(), GAME.resolve() / "gamedata", mode],
                                  cwd=root, env=env, stdin=subprocess.DEVNULL,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  creationflags=subprocess.CREATE_NO_WINDOW, timeout=900)
            report = proc.stdout.decode("utf-8", errors="replace")
            print(report, end="", flush=True)
            if proc.returncode:
                raise SystemExit(f"stockpauseframes {mode} exited with 0x{proc.returncode & 0xffffffff:08x}")
            for marker in markers:
                if marker not in report:
                    raise RuntimeError(f"Missing {marker!r} in {mode}")
            if list(profile.iterdir()):
                raise RuntimeError("Unexpected profile writes")

        run("record", "pause beat 11 move beat 12 tick 10 resume beat 13 tick 11",
            "saved Held.SC2Replay beats 102 commands 3")
        files = [root / name for name in ("Held.SC2Replay", "HeldOnly.SC2Replay", "Held.sav")]
        before = [file.read_bytes() for file in files]
        run("play", "replay finished 100 beats 102 commands 3")
        run("held", "replay finished 10 beats 12 commands 2")
        run("load", "restored tick 10 pause beat 1 resume beat 2 tick 11")
        run("restart", "saved LastGame.SC2Replay beats 21 commands 1")
        if before != [file.read_bytes() for file in files]:
            raise RuntimeError("Unexpected replay or save change")
        if (root / "LastGame.SC2Replay").read_bytes() != (root / "RestartCopy.SC2Replay").read_bytes():
            raise RuntimeError("Restart manual and automatic replays differ")


if __name__ == "__main__":
    check(BUILD / "port64_stockpauseframes.exe")
