"""Compare mounted UI reads and captured font registrations in both VFS modes."""
import struct
import subprocess
import zipfile
from check_diskread import BUILD, GAME, read_member
from check_fonts import read_material


def compare():
    def run(arch, mode):
        return subprocess.run([str(BUILD / f"{arch}_vfs.exe"), mode], cwd=BUILD,
                              input=read_material(), stdout=subprocess.PIPE, check=True).stdout

    items = []
    for package in ("ui", "fonts"):
        with zipfile.ZipFile(GAME / "gamedata" / (package + ".scd")) as z:
            for member in sorted(z.infolist(), key=lambda x: x.filename.lower()):
                items.append((member.filename.lower(), read_member(z, member)))
    for mode in ("--archives", "--catalog"):
        raw = run("orig32", mode)
        if raw != run("port64", mode):
            raise ValueError(f"Original and port differ for {mode}")
        cursor = total = 0
        for path, data in items:
            size, = struct.unpack_from("<I", raw, cursor)
            cursor += 4
            payload = raw[cursor:cursor + size]
            cursor += size
            if path.endswith(".enc") and mode == "--archives":
                if payload[:4] not in (b"\0\1\0\0", b"OTTO", b"ttcf"):
                    raise ValueError("Invalid decoded font")
            elif payload != data:
                raise ValueError(f"Changed payload for {path}")
            total += size
        if cursor != len(raw):
            raise ValueError("Unexpected trailing data")
        print(f"{mode}: {len(items)} UI and font payloads, {total:,} bytes matched")


if __name__ == "__main__":
    compare()
