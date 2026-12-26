"""One offline PC skirmish, then its automatic and manual replays without restarting the player."""

import os
from pathlib import Path
import re
import subprocess
import tempfile
import zipfile

from check_siminit import stage_terrain
from check_skirmish import BUILD, GAME, stage


def check(root):
    stage(root)
    level = "sc2_mp_002"
    stage_terrain(root / "data", level)
    path = f"maps/{level}/{level}.mapobjs.win.bdf"
    with zipfile.ZipFile(GAME / "gamedata" / "maps.scd") as archive:
        entry = next(item for item in archive.infolist() if item.filename.lower() == path)
        if entry.file_size > 64 << 20:
            raise ValueError("Oversized map object data")
        (root / "data" / path).write_bytes(archive.read(entry))
    profile = root / "profile"
    profile.mkdir()
    marker = root / "Taken.SC2Replay"
    marker.write_bytes(b"unrelated")
    before = set(root.iterdir())
    env = os.environ.copy()
    for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
        env[key] = str(profile)
    proc = subprocess.run(
        [BUILD / "port64_stockreplay.exe", GAME / "gamedata", "continuity", ""],
        cwd=root, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        timeout=1800, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    log = proc.stdout.decode("utf-8", errors="replace")
    lines = log.splitlines()
    print("\n".join(line for line in lines if not line.startswith("frame ")), flush=True)
    if proc.returncode or "released" not in lines or re.search(r"(?m)^callback |callback_errors [1-9]", log):
        raise SystemExit(f"Replay round trip failed with 0x{proc.returncode & 0xffffffff:08x}")
    # Pause and the move issued under it share tick 635. The final
    # publication reports the stop without another running simulation tick.
    beats = 930
    frames = [line for line in lines if line.startswith("frame ")]
    count = beats + 1  # include the published tick-zero frame
    if len(frames) != count * 4:
        raise SystemExit(f"Unexpected number of replay frames: {len(frames)}")
    for beat, expected in enumerate(frames[:count]):
        tick = min(927, beat - min(2, max(0, beat - 635)))
        if not expected.startswith(f"frame {tick} "):
            raise SystemExit(f"Unexpected tick at beat {beat}: {expected}")
        for run in range(1, 4):
            actual = frames[run * count + beat]
            if expected != actual:
                raise SystemExit(f"Replay {run} differs at beat {beat}\n{expected}\n{actual}")
    manual = root / "Late.SC2Replay"
    last = root / "LastGame.SC2Replay"
    if set(root.iterdir()) != before | {manual, last} or list(profile.iterdir()):
        raise SystemExit("Unexpected files in the local replay run")
    if marker.read_bytes() != b"unrelated" or manual.read_bytes() != last.read_bytes():
        raise SystemExit("Unexpected replay file contents")
    print("MP002 matched all 930 beats as observer and while following either commander")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="late-replay-", dir=BUILD) as folder:
        check(Path(folder).resolve())
