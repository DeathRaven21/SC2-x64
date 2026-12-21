"""Compare the two disk read paths and a separate ZIP decoder on supplied data."""
from pathlib import Path
import struct
import subprocess
import zipfile
import zlib

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
GAME = PORT.parents[1] / "SC2 Game Copy"


def sample(archive, name):
    entries = [e for e in archive.infolist()
               if e.filename.isascii() and 0 < e.file_size <= (2**21 if name == 'fonts' else 2**20)
               and e.compress_type in (0, 8)]
    if name in ("fonts", "ui"):
        return entries
    step = max(1, len(entries) // 16)
    return entries[::step][:16]


def read_member(archive, entry):
    # Some local headers use '\\' even when the central entry uses '/'.
    # zipfile.read rejects that mismatch. Check the normalized local name,
    # then independently decompress and validate the central size and CRC.
    f = archive.fp
    f.seek(entry.header_offset)
    header = f.read(30)
    if header[:4] != b"PK\x03\x04":
        raise ValueError(entry.filename)
    length, extra = struct.unpack_from("<HH", header, 26)
    name = f.read(length).decode("ascii").replace("\\", "/")
    if name != entry.filename:
        raise ValueError((entry.filename, name))
    f.seek(extra, 1)
    data = f.read(entry.compress_size)
    if entry.compress_type == 8:
        data = zlib.decompress(data, -15)
    if len(data) != entry.file_size or zlib.crc32(data) != entry.CRC:
        raise ValueError(entry.filename)
    return data


def compare():
    total = count = 0
    for name in ("fonts", "ui", "maps", "textures", "units"):
        path = GAME / "gamedata" / (name + ".scd")
        with zipfile.ZipFile(path) as archive:
            entries = sample(archive, name)
            if not entries:
                raise ValueError("Empty sample in " + path.name)
            request = ["../../../SC2 Game Copy/gamedata/" + path.name]
            expected = bytearray()
            for entry in entries:
                request.append(entry.filename.swapcase())
                expected += struct.pack("<I", entry.file_size)
                expected += read_member(archive, entry)
                total += entry.file_size
                count += 1
            for arch in ("orig32", "port64"):
                result = subprocess.run([str(BUILD / f"{arch}_diskread.exe"), "--archives"],
                                        cwd=BUILD, input="\n".join(request).encode("ascii"),
                                        stdout=subprocess.PIPE, check=True)
                if result.stdout != expected:
                    raise ValueError(f"{arch} output mismatch in {path.name}")
    print(f"{count} members, {total:,} uncompressed bytes matched in five archives")


if __name__ == "__main__":
    compare()
