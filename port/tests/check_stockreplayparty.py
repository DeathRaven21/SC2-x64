"""Replay one locally generated PC game with three humans, an AI and an observer."""

import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage
from check_stockreplay import compare


def run(root, mode):
    env = os.environ.copy()
    for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
        env[key] = str(root / "profile")
    proc = subprocess.run(
        [BUILD / "port64_stockreplayparty.exe", GAME / "gamedata", mode],
        cwd=root, env=env, stderr=subprocess.STDOUT, stdout=subprocess.PIPE,
        creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=900)
    log = proc.stdout.decode("utf-8", errors="replace")
    print("\n".join(line for line in log.splitlines() if not line.startswith("frame ")), flush=True)
    if (proc.returncode or "released party " + mode not in log or
            re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]", log)):
        raise SystemExit(f"{mode} failed with 0x{proc.returncode & 0xffffffff:08x}")
    return [line for line in log.splitlines() if line.startswith("frame ")]


def verify(data):
    at = 0

    def expect(value):
        nonlocal at
        if data[at:at + len(value)] != value:
            raise SystemExit(f"Unexpected replay field at {at}")
        at += len(value)

    def blob():
        nonlocal at
        length, = struct.unpack_from("<I", data, at)
        at += 4 + length
        if at > len(data):
            raise SystemExit("Truncated scenario or team")

    expect(b"Supreme Commander v1.26\0\r\n\0Replay v1.9\r\n/maps/sc2_mp_001/sc2_mp_001.scmap\0\r\n\x1a\0")
    blob()
    blob()
    expect(b"\x04")
    for name in (b"Player", b"West", b"East", b"Observer"):
        expect(name + b"\0")
        at += 4
    expect(b"\0\x04")
    for sources in (b"\0\xff", b"\xff", b"\1\xff", b"\2\xff"):
        blob()
        expect(sources)
    expect(struct.pack("<I", 1234))
    expect(struct.pack("<BHB", 1, 4, 0))
    for tick in range(140):
        if tick in (10, 20, 30):
            if tick != 10:
                expect(struct.pack("<BHB", 1, 4, tick // 10 - 1))
            kind, size = struct.unpack_from("<BH", data, at)
            if kind != 15 or size < 4:
                raise SystemExit(f"Missing move at tick {tick}")
            at += size
        expect(struct.pack("<BHI", 0, 7, 1))
    if at != len(data):
        raise SystemExit("Unexpected commands after the final beat")


def main():
    with tempfile.TemporaryDirectory(prefix="party-", dir=BUILD) as folder:
        root = Path(folder).resolve()
        stage(root)
        (root / "profile").mkdir()
        marker = root / "Taken.SC2Replay"
        with marker.open("xb") as stream:
            stream.write(b"unrelated")
        path = root / "Party.SC2Replay"
        expected = set(root.iterdir()) | {path}
        original = run(root, "record")
        data = path.read_bytes()
        verify(data)
        if len(original) != 140:
            raise SystemExit("Missing party simulation frames")
        compare(original, run(root, "play"))
        if path.read_bytes() != data or marker.read_bytes() != b"unrelated":
            raise SystemExit("A local replay changed")
        if set(root.iterdir()) != expected or list((root / "profile").iterdir()):
            raise SystemExit("Unexpected file or profile output")
    print("stockreplayparty matched all 140 ticks")


if __name__ == "__main__":
    main()
