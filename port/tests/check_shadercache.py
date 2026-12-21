"""Compare every shader cache record to the original library and a separate decoder."""
from pathlib import Path
import hashlib
import struct
import subprocess
import zipfile

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
DATA = PORT.parents[1] / "SC2 Game Copy" / "gamedata"


def compare():
    with zipfile.ZipFile(DATA / "effects.scd") as archive:
        cache = archive.read("effects/shader_cache.win.scr")
    sources = DATA / "lua.scd" / "effects"
    hashes = {p.name.lower(): hashlib.md5(p.read_bytes()).digest() for p in sources.glob("*.hlsl")}
    pos = 0
    expected = bytearray(b"[/effects/state_presets.lua]")

    def take(size):
        nonlocal pos
        pos += size
        if pos > len(cache):
            raise ValueError("Shader cache ended early")
        return cache[pos-size:pos]

    def word():
        return struct.unpack("<I", take(4))[0]

    def string():
        return take(cache.index(0, pos) - pos + 1)[:-1]

    def emit(value):
        expected.extend(struct.pack("<I", len(value)))
        expected.extend(value)

    def label(name):
        expected.extend(b"[" + name + b"]")

    if word() != 8:
        raise ValueError("Unsupported cache version")
    common = take(16)
    if common != hashes["global_constants.hlsl"]:
        raise ValueError("Global constants have changed")
    emit(common)
    count = word()
    emit(struct.pack("<I", count))
    total = 0
    for _ in range(count):
        path, technique = string(), string()
        flags, option, digest, pairs = word(), take(1)[0], take(16), word()
        if digest != hashes[path.split(b"/")[-1].decode("ascii").lower()]:
            raise ValueError(f"Source has changed for {path}")
        label(path)
        label(technique)
        expected.extend(f" {flags:x} {option} {pairs} ".encode("ascii"))
        emit(digest)
        for _ in range(pairs):
            label(string())
            label(string())
        for token in (0xfffe0300, 0xffff0300):
            code = take(word())
            if len(code) % 4 or code[:4] != struct.pack("<I", token):
                raise ValueError("Unexpected shader stage")
            emit(code)
            total += len(code)
    if pos != len(cache) or not count:
        raise ValueError("Invalid record count")

    for arch in ("orig32", "port64"):
        proc = subprocess.run([str(BUILD / f"{arch}_shadercache.exe"), "--archives"],
                              cwd=BUILD, stdout=subprocess.PIPE, check=True)
        if proc.stdout != expected:
            mismatch = next((i for i, (a, b) in enumerate(zip(proc.stdout, expected)) if a != b),
                            min(len(proc.stdout), len(expected)))
            raise ValueError(f"{arch} mismatch at byte {mismatch}, got {len(proc.stdout)} bytes")
    print(f"{count:,} shader pairs, {total:,} bytecode bytes, {len(expected):,} transcript bytes matched")


if __name__ == "__main__":
    compare()
