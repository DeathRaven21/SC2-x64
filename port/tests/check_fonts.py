"""Compare real supplied font registrations in memory, without invoking GDI."""
from pathlib import Path
import struct
import subprocess
import zipfile

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
GAME = PORT.parents[1] / "SC2 Game Copy"


def read_material():
    """Read the per-build data referenced by 0x433300 from the supplied image."""
    with (GAME / "bin" / "SupremeCommander2.exe").open("rb") as image:
        image.seek(0x3C)
        pe, = struct.unpack("<I", image.read(4))
        image.seek(pe)
        if image.read(4) != b"PE\x00\x00":
            raise ValueError("Expected the supplied game image")
        _, count, _, _, _, size, _ = struct.unpack("<HHIIIHH", image.read(20))
        optional = image.read(size)
        base, = struct.unpack_from("<I", optional, 28)
        for _ in range(count):
            _, start, length, position = struct.unpack_from("<4I", image.read(40), 8)
            offset = 0x133C114 - base - start
            if 0 <= offset <= length - 42:
                image.seek(position + offset)
                data = image.read(42)
                if len(data) == 42:
                    return data
    raise ValueError("Missing font initialization material")


def read_members():
    with zipfile.ZipFile(GAME / "gamedata" / "fonts.scd") as archive:
        return [("/" + entry.filename, archive.read(entry)) for entry in archive.infolist()
                if entry.filename.lower().startswith("fonts/") and ".ttf" in entry.filename.lower()]


def compare():
    members = read_members()
    if not members:
        raise ValueError("No matching font files")
    data = bytearray(read_material())
    data += struct.pack("<I", len(members))
    for name, contents in members:
        for field in (name.encode("utf-8"), contents):
            data += struct.pack("<I", len(field))
            data += field

    def run(arch):
        return subprocess.run([str(BUILD / f"{arch}_cd3dfonts.exe"), "--archives"],
                              cwd=BUILD, input=data, stdout=subprocess.PIPE, check=True).stdout

    result = run("orig32")
    if run("port64") != result:
        raise ValueError("Registered font bytes differ between architectures")
    cursor = total = wrapped = 0
    for name, contents in members:
        length, = struct.unpack_from("<I", result, cursor)
        cursor += 4
        payload = result[cursor:cursor+length]
        if len(payload) != length or length < 12:
            raise ValueError("Invalid registration size")
        if name.lower().endswith(".enc"):
            wrapped += 1
            if payload[:4] not in (b"\0\1\0\0", b"OTTO", b"ttcf"):
                raise ValueError("Expected a decoded font")
        elif payload != contents:
            raise ValueError("Plain font registration changed the file")
        cursor += length
        total += length
    if cursor != len(result):
        raise ValueError("Unexpected additional registrations")
    print(f"{len(members)} fonts including {wrapped} wrapped, {total:,} registered bytes matched")


if __name__ == "__main__":
    compare()
