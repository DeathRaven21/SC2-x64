"""Run only the pinned bootstrap scripts and compare two mounted data files."""
import struct
import subprocess
import zipfile
from check_diskread import BUILD, GAME, read_member


def compare():
    payload = subprocess.run([str(BUILD / "port64_diskboot.exe"), "--supplied"],
                             cwd=BUILD, stdout=subprocess.PIPE, check=True).stdout
    cursor = 0
    for package, name in (("ui", "ui/Scenes/wait_anim/wait_anim.win.bdf"), ("fonts", "fonts/ARIAL.TTF")):
        with zipfile.ZipFile(GAME / "gamedata" / (package + ".scd")) as archive:
            data = read_member(archive, archive.getinfo(name))
        size, = struct.unpack_from("<I", payload, cursor)
        cursor += 4
        if size != len(data) or payload[cursor:cursor + size] != data:
            raise ValueError(f"Unexpected boot file contents for {name}")
        cursor += size
        print(f"{name} matched {size:,} bytes after bootstrap")
    if cursor != len(payload):
        raise ValueError("Unexpected trailing data")


if __name__ == "__main__":
    compare()
