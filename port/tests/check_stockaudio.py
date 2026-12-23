"""Native 48 kHz mixing and PC event checks, without an output device."""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile

from check_stockaudiobank import BUILD, SAMPLE

EXE = BUILD / "port64_stockaudio.exe"


def fixture(path):
    records, data = bytearray(), bytearray()

    def add(channels, rate, pcm, loop_start, loop_end):
        stored = (len(pcm) + 31) & ~31
        header = SAMPLE.pack(80, b"wave", len(pcm) // (2 * channels), stored,
                             loop_start, loop_end, 0x2130 if channels == 1 else 0x2150,
                             rate, 255, 128, 128, channels)
        records.extend(header.ljust(80, b"\0"))
        data.extend(pcm.ljust(stored, b"\x7f"))

    add(1, 24000, struct.pack("<6h", *(4096 * i for i in range(6))), 1, 3)
    add(2, 48000, b"".join(struct.pack("<hh", i-4096, 16384-i) for i in range(8203)), 0, 8202)
    add(1, 44100, struct.pack("<10003h", *((i*6371) % 65536 - 32768 for i in range(10003))), 0, 10002)
    path.write_bytes(b"FSB4" + struct.pack("<5I", 3, len(records), len(data), 0x40000, 0x20)
                     + bytes(24) + records + data)


def check(root, projects=None, banks=None):
    path = root / "mixed.fsb"
    fixture(path)
    subprocess.run([EXE, "voices", path], cwd=root, check=True, timeout=120)
    if projects and banks:
        subprocess.run([EXE, "events", Path(projects).resolve(), Path(banks).resolve()],
                       cwd=root, check=True, timeout=600)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--projects", type=Path)
    parser.add_argument("--banks", type=Path)
    args = parser.parse_args()
    if bool(args.projects) != bool(args.banks):
        parser.error("Pass both --projects and --banks to check real events")
    with tempfile.TemporaryDirectory(prefix="audio-", dir=BUILD) as folder:
        check(Path(folder), args.projects, args.banks)
