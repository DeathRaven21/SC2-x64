"""Offline comparison of shipped shader pairs and their effect states."""
import argparse
import hashlib
import re
import subprocess
import tempfile
import zipfile
from pathlib import Path

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
DATA = PORT.parents[1] / "SC2 Game Copy" / "gamedata"
SOURCES = ("global_constants", "decal", "effects", "frame", "primbatcher",
           "sky", "stencil", "terrain", "unit", "water")


def bundle(root, rebuild):
    # Only the inspected table initializer runs. Its 813 Lua instructions
    # are NEWTABLE, SETTABLE, SETGLOBAL and RETURN. No mod paths are mounted.
    shaders = DATA / "lua.scd" / "effects"
    states = (shaders / "state_presets.lua").read_bytes()
    if hashlib.sha256(states).hexdigest() != "947cef2bb178c4d304e856f13782fb358c491c442f3693463330d25f697b5ca9":
        raise ValueError("Unrecognized state presets")
    with zipfile.ZipFile(DATA / "effects.scd") as archive:
        cache = archive.read("effects/shader_cache.win.scr")
    if hashlib.sha256(cache).hexdigest() != "fefdad176dc314951ea7fa6faf8a187582ea0385b35d371a1cdef909d25a6e82":
        raise ValueError("Unrecognized shader cache")
    if rebuild:
        # Change only the shared-source digest, leaving the original files alone.
        cache = cache[:4] + bytes([cache[4] ^ 1]) + cache[5:]
    digest = hashlib.sha256()
    with zipfile.ZipFile(root / "effects.scd", "x") as output:
        output.writestr("effects/state_presets.lua", states)
        output.writestr("effects/shader_cache.win.scr", cache)
        for name in SOURCES:
            file = name + ".hlsl"
            source = (shaders / file).read_bytes()
            digest.update(source)
            output.writestr("effects/" + file, source)
    if digest.hexdigest() != "b7faf7b586ca29121cbc68f1ec0dfd739ebd100878c87fbfd44ab51d71bdb52b":
        raise ValueError("Unrecognized HLSL sources")


def bytecode_hash(trace):
    # D3DX profile queries and creation callbacks occur at different times
    # on cache hits. Compare each stage without those intervening events.
    record = re.compile(rb"\[/effects/[\w]+\.hlsl\]\[[\w]+\]")
    pos = 0
    result = hashlib.sha256()
    for _ in range(6112):
        label = record.search(trace, pos)
        if not label:
            raise ValueError("Missing shader pair")
        end = label.end() + 16
        result.update(trace[label.start():end])
        pos = end
        for token in (b"\0\3\xfe\xff", b"\0\3\xff\xff"):
            if trace[pos:pos+2] != b"+ ":
                raise ValueError(f"Missing shader at {pos}")
            start = trace.index(b"|", pos) + 1
            size = int(trace[pos+2:start-1], 16)
            pos = start + size
            if trace[start:start+4] != token or pos > len(trace) or size % 4:
                raise ValueError(f"Invalid bytecode at {start}")
            result.update(trace[start:pos])
    return result.hexdigest()


def compare(rebuild=False):
    results = []
    with tempfile.TemporaryDirectory(prefix="shader_archive_", dir=BUILD) as tmp:
        root = Path(tmp)
        bundle(root, rebuild)
        for arch in ("orig32", "port64"):
            proc = subprocess.run([str(BUILD / f"{arch}_shaderbuild.exe"), "--archives=" + root.name],
                                  cwd=BUILD, capture_output=True)
            if proc.returncode:
                raise RuntimeError(f"{arch} failed with {proc.returncode}\n{proc.stderr.decode(errors='replace')}")
            print(arch, proc.stderr.decode().strip(), flush=True)
            results.append((proc.stdout, proc.stderr))
    a, b = results
    if a[0] != b[0]:
        offset = next((i for i, values in enumerate(zip(a[0], b[0])) if values[0] != values[1]),
                      min(len(a[0]), len(b[0])))
        raise ValueError(f"Shader comparison failed at byte {offset} of {len(a[0])} / {len(b[0])}")
    if (a[1] != b[1] or b"pairs=6112 vertex=16 pixel=35 samplerPresets=20 renderPresets=43" not in a[1]
            or b"shaders=12224 vertexSlots=0 pixelSlots=36316" not in a[1]):
        raise ValueError("Incorrect shader counts")
    digest = bytecode_hash(a[0])
    print(f"{len(a[0]):,} matching bytes, shader digest {digest}", flush=True)
    return digest


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--rebuild", action="store_true", help="recompile all HLSL permutations as well")
    options = parser.parse_args()
    cached = compare()
    if options.rebuild:
        if cached != compare(True):
            raise ValueError("Rebuilt bytecode differs from the shipped cache")
        print("All rebuilt shader pairs match the supplied cache")
