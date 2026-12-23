"""Compare native PC FSB4 sample reads with the supplied PCM data.

Run standalone for synthetic tests. Optionally pass a directory of plain
PC banks and --samples pointing at independent WAV exports. No output
device or external sound library is needed.
"""
import argparse
import struct
import subprocess
import tempfile
import wave
from pathlib import Path

BUILD = Path(__file__).resolve().parents[1] / "build"
EXE = BUILD / "port64_stockaudiobank.exe"
SAMPLE = struct.Struct("<H30s6IHhHH")
BANKS = {"Extra": 123, "SC2_AMB": 5, "SC2_AMB_Important": 3, "SC2_DLC1": 39,
         "SC2_Final_Sounds": 168, "SC2_Final_Sounds_loops": 57,
         "SC2_MUSIC": 28, "SC2_VO": 1573, "WEAPONS": 105}


def directory(path):
    with path.open("rb") as stream:
        magic, n, size, data, version, flags = struct.unpack("<4s5I", stream.read(24))
        assert (magic, version, flags) == (b"FSB4", 0x40000, 0x20)
        assert size <= 16 << 20 and n <= 65536
        stream.seek(48)
        table = stream.read(size)
    offset, pos = 48 + size, 0
    result = []
    for _ in range(n):
        length, name, *fields = SAMPLE.unpack_from(table, pos)
        result.append((name.split(b"\0")[0], *fields, offset))
        offset += fields[1]
        pos += length
    assert offset == path.stat().st_size == 48 + size + data
    return result


def read_wav(path, rate, channels, frames):
    with wave.open(str(path), "rb") as sample:
        assert sample.getframerate() == rate and sample.getnchannels() == channels
        assert sample.getsampwidth() == 2 and sample.getnframes() >= frames
        return sample.readframes(frames)


def check(path, bad=(), exports=None, full=False):
    entries = directory(path)
    requests, expected, header = [], bytearray(), bytearray()
    with path.open("rb") as stream:
        for i, (name, *fields) in enumerate(entries):
            frames, _, _, _, _, rate, _, _, _, channels, offset = fields
            header += (name.hex() + " " + " ".join(map(str, fields)) + "\n").encode()
            wav = name.decode("latin1")
            if not wav.lower().endswith(".wav"):
                wav += ".wav"
            if exports and wav in exports:
                data = read_wav(exports.pop(wav), rate, channels, frames)
                for first in range(0, frames, 65536):
                    requests.append((i, first, min(65536, frames - first)))
                expected.extend(data)
            if full or i in {0, len(entries)//2, len(entries) - 1}:
                count = min(23, frames)
                for first in sorted({0, frames - count, (frames - count)//2}):
                    requests.append((i, first, count))
                    stream.seek(offset + first * channels * 2)
                    expected.extend(stream.read(count * channels * 2))
    commands = "".join("%d %d %d\n" % r for r in reversed(requests)).encode()
    # Deliberately read in reverse order, including across waves, to detect a
    # reader that advances a shared file cursor without seeking for each voice.
    result = subprocess.run([EXE, path, *bad], input=commands, stdout=subprocess.PIPE,
                            timeout=900, check=True).stdout
    if not result.startswith(header):
        raise SystemExit(f"{path.name} directory mismatch")
    end = len(expected)
    pos = len(header)
    for i, first, count in reversed(requests):
        size = count * entries[i][-2] * 2
        if result[pos:pos+size] != expected[end-size:end]:
            raise SystemExit(f"{path.name} wave {i} frame {first} PCM mismatch")
        pos += size
        end -= size
    assert end == 0 and pos == len(result)
    print(f"{path.name} checked {len(entries)} entries, {len(requests)} reads, {len(expected)} PCM bytes",
          flush=True)
    return len(entries)


def synthetic(root):
    def entry(size, n, channels):
        header = SAMPLE.pack(size, b"same-name", n, 32, 1, n-1,
                             0x2130 if channels == 1 else 0x80002150,
                             22050, 204, -10, 60, channels)
        return header.ljust(size, b"\0")

    table = entry(80, 7, 1) + entry(348, 5, 2) + bytes(20)
    data = b"FSB4" + struct.pack("<5I", 2, len(table), 64, 0x40000, 0x20) + bytes(24)
    data += table + bytes(range(64))
    valid = root / "valid.fsb"
    valid.write_bytes(data)
    invalid = [data[:24], data[:-1], data + b"\0"]
    for pos, fmt, val in ((0, "I", 0), (4, "I", 0xffffffff), (4, "I", 1),
                          (8, "I", 0xffffff00), (12, "I", 0), (16, "I", 0),
                          (20, "I", 0x60), (48, "H", 0), (128, "H", 600),
                          (80, "I", 0x80000001), (84, "I", 100), (84, "I", 16),
                          (88, "I", 7), (92, "I", 7), (96, "I", 0x2330),
                          (96, "I", 0xa130), (100, "I", 0), (110, "H", 2), (110, "H", 0)):
        corrupt = bytearray(data)
        struct.pack_into("<" + fmt, corrupt, pos, val)
        invalid.append(corrupt)
    bad = []
    for i, blob in enumerate(invalid):
        path = root / f"invalid{i}.fsb"
        path.write_bytes(blob)
        bad.append(path)
    check(valid, bad, full=True)
    print(f"Rejected {len(bad)} invalid banks and retained the original directory")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("banks", nargs="?", type=Path)
    parser.add_argument("--samples", type=Path)
    parser.add_argument("--full", action="store_true", help="sample every wave")
    args = parser.parse_args()
    if args.samples and not args.banks:
        parser.error("--samples requires a bank directory")
    with tempfile.TemporaryDirectory(prefix="bank-", dir=BUILD) as folder:
        synthetic(Path(folder))
    if args.banks:
        samples = {f.name: f for f in args.samples.glob("*.wav")} if args.samples else {}
        if args.samples and not samples:
            raise SystemExit("No reference WAV files found")
        for bank, count in BANKS.items():
            if check(args.banks / (bank + ".fsb"), exports=samples, full=args.full) != count:
                raise SystemExit(f"Unexpected sample count for {bank}")
        if samples:
            raise SystemExit(f"Unmatched WAV exports {sorted(samples)}")
        print(f"Verified {sum(BANKS.values())} PC sample entries in {len(BANKS)} banks")
