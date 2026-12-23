"""Run the stock PC range and strategic view shortcuts in an isolated local match."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockranges-", dir=executable.parent) as folder:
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
            raise SystemExit(f"stockranges exited with 0x{result.returncode & 0xffffffff:08x}")
        for marker in (
            b"filters tick 10 W 0 I 0 O 1 WaypointAbility",
            b"six stock definitions and empty initial pass verified",
            b"filters tick 11 W 1 I 0 O 1 WaypointAbility Maximum Shields",
            b"weapon radii 3 to 20, odd and even masks and hidden passes verified",
            b"filters tick 12 W 1 I 1 O 1 WaypointAbility Maximum Shields Radar Sonar AllIntel",
            b"radar radius 60 with original selected and hovered colors verified",
            b"filters tick 13 W 0 I 1 O 1 WaypointAbility Radar Sonar AllIntel",
            b"filters tick 14 W 1 I 1 O 1 WaypointAbility Radar Sonar AllIntel Maximum Shields",
            b"filters tick 15 W 1 I 0 O 1 WaypointAbility Maximum Shields",
            b"filters tick 16 W 0 I 0 O 1 WaypointAbility",
            b"Ctrl-W and Ctrl-I preserved filter ordering and cleared stale masks",
            b"filters tick 17 W 0 I 0 O 0 WaypointAbility",
            b"filters tick 18 W 0 I 0 O 1 WaypointAbility",
            b"Ctrl-O changed the strategic view request and retained command notifications",
            b"stockranges passed",
            b"finished 80 callback_errors 0 fatal 0",
        ):
            if marker not in result.stdout:
                raise RuntimeError(f"Missing {marker!r}")


if __name__ == "__main__":
    check(BUILD / "port64_stockranges.exe")
