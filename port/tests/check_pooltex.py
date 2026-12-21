"""Read the game's texture packs through both resource managers with a recording GAL."""
import itertools
from pathlib import Path
import subprocess
import zipfile

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
GAME = PORT.parents[1] / "SC2 Game Copy"


def compare():
    total = count = packs = 0
    for path in sorted((GAME / "gamedata").glob("*.scd")):
        if not path.is_file() or path.name.startswith("_"):
            continue  # mod maps
        with zipfile.ZipFile(path) as z:
            entries = [e for e in z.infolist()
                       if e.filename.lower().endswith((".dds", ".bmp", ".png", ".tga", ".jpg"))]
        if not entries:
            continue
        request = ["../../../SC2 Game Copy/gamedata/" + path.name]
        request += [e.filename.swapcase() for e in entries]
        expected = [f"{e.file_size} {e.CRC:08x}".encode() for e in entries]
        for arch in ("orig32", "port64"):
            proc = subprocess.run([str(BUILD / f"{arch}_pooltex.exe"), "--archives"],
                                  cwd=BUILD, input="\n".join(request).encode("ascii"),
                                  stdout=subprocess.PIPE, check=True)
            for i, (got, want) in enumerate(itertools.zip_longest(proc.stdout.splitlines(), expected)):
                if got != want:
                    raise ValueError((arch, path.name, request[i+1:i+2], got, want))
        print(f"{path.name} matched {len(entries):,} uploads", flush=True)
        count += len(entries)
        total += sum(e.file_size for e in entries)
        packs += 1
    if not count:
        raise ValueError("No texture archives found")
    print(f"{count:,} uploads from {packs} packs, {total:,} bytes matched ZIP sizes and CRCs")


if __name__ == "__main__":
    compare()
