"""Run the PC strategic overlay and selection checks in an isolated local match."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockstrategicplay-", dir=executable.parent) as folder:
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
            raise SystemExit(f"stockstrategicplay exited with 0x{result.returncode & 0xffffffff:08x}")
        for marker in (
            b"Ctrl-O toggled both shipped strategic scenes and left templates passive",
            b"M grouped two UEF tanks at their projected midpoint",
            b"Checkbox rollover, cancelled release, selection and Shift selection verified",
            b"Modal, hidden HUD, display order, camera distance fade and Ctrl-O verified",
            b"One tank hid the group and the last removal cleared the active handles",
            b"stockstrategicplay passed",
            b"finished 80 callback_errors 0 fatal 0",
        ):
            if marker not in result.stdout:
                raise RuntimeError(f"Missing {marker!r}")


if __name__ == "__main__":
    check(BUILD / "port64_stockstrategicplay.exe")
