"""Replay PC tactical pings and persistent map markers across four observer perspectives."""
import ctypes
import os
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def launch(root, env, mode):
    result = subprocess.run([BUILD / "port64_stockping.exe", GAME / "gamedata", mode],
                            cwd=root, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, timeout=1200,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    log = result.stdout.decode("utf-8", errors="replace").splitlines()
    print(*log, sep="\n")
    result.check_returncode()
    assert not any(re.search(r"^callback |callback_errors [1-9]|fatal [1-9]", line) for line in log)
    return log


def check(root):
    stage(root)
    profile = root / "profile"
    profile.mkdir()
    marker = root / "Taken.SC2Replay"
    marker.write_bytes(b"unrelated")
    before = set(root.iterdir())
    env = os.environ.copy()
    for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
        env[key] = str(profile)
    log = launch(root, env, "--replay")
    assert "finished 635 callback_errors 0 fatal 0" in log
    assert "replay finished 635 beats 635 commands 7" in log
    expected = [
        ("alert", 20, 0, 1, 1),
        ("move", 145, 2, 1, 1),
        ("attack", 270, 1, 0, 0),
        ("alert", 395, -1, 1, 0),
        ("attack", 520, 0, 1, 1),
    ]
    assert [line for line in log if line.startswith("record ping ")] == [
        f"record ping {name} tick {tick} focus 0 model 1 overlay 1"
        for name, tick, *_ in expected]
    assert [line for line in log if line.startswith("watch ping ")] == [
        f"watch ping {name} tick {tick} focus {focus} model {model} overlay {overlay}"
        for name, tick, focus, model, overlay in expected]
    tactical = root / "Pings.SC2Replay"
    assert set(root.iterdir()) - before == {tactical}
    original = tactical.read_bytes()
    named = launch(root, env, "--markers")
    assert "finished 162 callback_errors 0 fatal 0" in named
    assert "replay finished 162 beats 162 commands 4" in named
    for mode in ("record", "watch"):
        assert f"{mode} named marker create, rename, move, delete and graph visibility passed" in named
    limit = launch(root, env, "--limit")
    assert "finished 232 callback_errors 0 fatal 0" in limit
    assert "15 marker limit, modal input, Enter, Escape, OK and slot reuse passed" in limit
    assert marker.read_bytes() == b"unrelated" and tactical.read_bytes() == original
    assert not list(profile.iterdir())
    assert set(root.iterdir()) - before == {tactical, root / "Markers.SC2Replay"}


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockreplaypings-", dir=BUILD) as folder:
        check(Path(folder))
