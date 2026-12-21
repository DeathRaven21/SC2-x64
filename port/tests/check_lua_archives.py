"""Load the supplied .lua and .bp files in the native SC2 Lua interpreter without running them."""
import struct
import subprocess
import zipfile
from pathlib import Path

from check_dds_archives import BUILD, GAME, open_member


def scripts():
    for path in sorted(GAME.rglob("*.scd")):
        if not path.is_file() or not path.resolve().is_relative_to(GAME) or not zipfile.is_zipfile(path):
            continue
        with zipfile.ZipFile(path) as archive:
            for item in archive.infolist():
                if item.filename.lower().endswith((".lua", ".bp")):
                    with open_member(archive, item) as f:
                        yield f"{path.relative_to(GAME)}!{item.filename}", f.read()
    for ext in ("*.lua", "*.bp"):
        for path in sorted(GAME.rglob(ext)):
            if path.is_file() and path.resolve().is_relative_to(GAME):
                yield str(path.relative_to(GAME)), path.read_bytes()


def main():
    n = size = 0
    with subprocess.Popen([BUILD / "check_lua.exe"], stdin=subprocess.PIPE) as proc:
        for path, data in scripts():
            name = ("@" + path).encode("utf-8")
            proc.stdin.write(struct.pack("<II", len(name), len(data)))
            proc.stdin.write(name)
            proc.stdin.write(data)
            n += 1
            size += len(data)
        proc.stdin.write(bytes(8))
        proc.stdin.close()
        code = proc.wait()
    print(f"Read {n:,} scripts and blueprints, {size:,} bytes")
    return code


if __name__ == "__main__":
    raise SystemExit(main())
