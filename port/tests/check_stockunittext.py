"""Run the stock Ctrl-K path and its MAUI labels in an isolated local match."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockunittext-", dir=executable.parent) as folder:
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
            raise SystemExit(f"stockunittext exited with 0x{result.returncode & 0xffffffff:08x}")
        for marker in (
            b"countdown tick 11 text 5 alpha 0.90",
            b"projected text, shadow and hidden HUD passed",
            b"Ctrl-K cancellation preserved the engineer",
            b"campaign commander protected in a mixed selection",
            b"sim command 41 first label 42 deaths 91 91",
            b"floating unit text shares the same pass",
            b"stockunittext passed",
            b"finished 98 callback_errors 0 fatal 0",
        ):
            if marker not in result.stdout:
                raise RuntimeError(f"Missing {marker!r}")


if __name__ == "__main__":
    check(BUILD / "port64_stockunittext.exe")
