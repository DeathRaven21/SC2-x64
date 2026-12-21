"""Record complete local command streams and play each in a fresh process."""

import ctypes
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def launch(root, mode, name):
    exe = BUILD / "port64_stockreplay.exe"
    process = subprocess.run([exe, GAME / "gamedata", mode, name], cwd=root,
                             stderr=subprocess.STDOUT, stdout=subprocess.PIPE, timeout=540)
    log = process.stdout.decode("utf-8", errors="replace")
    print("\n".join(line for line in log.splitlines() if not line.startswith("frame ")))
    if process.returncode or "released" not in log or re.search(r"(?m)^callback |callback_errors [1-9]", log):
        raise SystemExit(f"{mode} failed with 0x{process.returncode & 0xffffffff:08x}")
    return [line for line in log.splitlines() if line.startswith("frame ")]


def verify_wire(data, armies):
    prefix = b"Supreme Commander v1.26\0\r\n\0Replay v1.9\r\nSkirmish\0\r\n\x1a\0"
    if not data.startswith(prefix):
        raise SystemExit("Unexpected product, format or game name")
    at = len(prefix)

    def blob():
        nonlocal at
        length, = struct.unpack_from("<I", data, at)
        at += 4 + length
        return data[at-length:at]

    if blob() or not blob():
        raise SystemExit("Unexpected scenario fields")
    source = b"\x01Player 1\0" + struct.pack("<IBB", 0, 0, armies)
    if data[at:at+len(source)] != source:
        raise SystemExit("Missing player source")
    at += len(source)
    for team in range(armies):
        ids = b"\0\xff" if not team else b"\xff"
        if not blob() or data[at:at+len(ids)] != ids:
            raise SystemExit(f"Invalid command sources for army {team}")
        at += len(ids)
    if struct.unpack_from("<I", data, at) != (73531,):
        raise SystemExit("Missing launch seed")
    at += 4
    orders = []
    beats = 0
    while at < len(data):
        kind, length = struct.unpack_from("<BH", data, at)
        if length < 3 or length > len(data)-at:
            raise SystemExit("Bad frame length")
        payload = data[at+3:at+length]
        if kind == 0:
            if payload != struct.pack("<I", 1):
                raise SystemExit("Unexpected advance")
            beats += 1
        else:
            orders.append((beats, kind, payload))
        at += length
    types = [(0, 1), (10, 15)] + [(278, 15)] * 5 + [(278, 18), (290, 15), (290, 18), (305, 15)]
    if beats != 485 or [(b, t) for b, t, _ in orders] != types or orders[0][2] != b"\0":
        raise SystemExit("Wrong order kinds or beat boundaries")
    if (b"uub0001\0" not in orders[1][2] or
            any(b"uul0101\0" not in p for _, _, p in orders[2:7]) or
            b"uul0002\0" not in orders[8][2]):
        raise SystemExit("Wrong factory or queue")


def compare(wanted, actual):
    if len(actual) != len(wanted):
        raise SystemExit(f"Expected {len(wanted)} ticks, got {len(actual)}")
    for index, (a, b) in enumerate(zip(wanted, actual), 1):
        if a != b or not a.startswith(f"frame {index} "):
            raise SystemExit(f"First mismatch at tick {index}\n{a}\n{b}")


def fixture(path, value):
    with path.open("xb") as stream:
        stream.write(value)


def check(root, multi):
    stage(root)
    name = "Teams.SC2ReplayDLC" if multi else "Battle.SC2Replay"
    marker = root / "Taken.SC2Replay"
    fixture(marker, b"unrelated")
    baseline = launch(root, "multi" if multi else "record", name)
    data = (root / name).read_bytes()
    verify_wire(data, 3 if multi else 2)
    if marker.read_bytes() != b"unrelated" or len(baseline) != 485:
        raise SystemExit("Reserved file changed or incomplete recording")
    compare(baseline, launch(root, "play", name))
    if (root / name).read_bytes() != data:
        raise SystemExit("Replay changed on read")
    partial = "Midpoint.SC2Replay"
    if not data.startswith((root / partial).read_bytes()):
        raise SystemExit("The in-progress copy differs from the recorded prefix")
    if not multi:
        compare(baseline[:290], launch(root, "play", partial))
        fixture(root / "Short.SC2Replay", data[:-1])
        fixture(root / "Foreign.SC2Replay", b"?" + data[1:])
        fixture(root / "BadFrame.SC2Replay", data[:-7] + b"\x00\x02\x00")
        launch(root, "reject", name)
    print(f"{name} matched all {len(baseline)} ticks")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    for teams in (False, True):
        with tempfile.TemporaryDirectory(prefix="replay-", dir=BUILD) as folder:
            check(Path(folder), teams)
