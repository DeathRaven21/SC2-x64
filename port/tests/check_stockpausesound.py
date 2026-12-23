"""Check the PC pause script callbacks against the offline player and explicit clear banks."""
import argparse
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def check(executable, banks):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockpausesound-", dir=executable.parent) as folder:
        root = Path(folder)
        stage(root)
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        env["SC2_PCM_BANKS"] = str(banks.resolve(strict=True))

        def run(mode, *markers):
            result = subprocess.run([executable.resolve(), GAME.resolve() / "gamedata", mode],
                                    cwd=root, env=env, stdin=subprocess.DEVNULL,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                    creationflags=subprocess.CREATE_NO_WINDOW, timeout=900)
            report = result.stdout.decode("utf-8", errors="replace")
            print(report, end="", flush=True)
            if result.returncode:
                raise SystemExit(f"stockpausesound {mode} exited with 0x{result.returncode & 0xffffffff:08x}")
            for marker in ("Player audio opened offline events 2730 banks 9", *markers):
                if marker not in report:
                    raise RuntimeError(f"Missing {marker!r} in {mode}")
            if list(profile.iterdir()):
                raise RuntimeError("Unexpected profile writes")

        run("record", "frames continuous across pause and resume")
        replay = root / "Voice.SC2Replay"
        before = replay.read_bytes()
        run("play", "observer local holds separated from recorded pause audio callbacks",
            "replay finished 11 beats 12 commands 2")
        if not before or before != replay.read_bytes():
            raise RuntimeError("Unexpected recording change")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--banks", type=Path, required=True)
    args = parser.parse_args()
    check(BUILD / "port64_stockpausesound.exe", args.banks)
