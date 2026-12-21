"""Check the supplied wreckage methods in fresh simulated games."""
import math
import re
import struct
import subprocess
from collections import Counter
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
GAME = PORT.parents[1] / "SC2 Game Copy"


def members(groups=(("Unit", ("CreateWreckageProp",)),
                    ("Prop", ("SetPropCollision", "StartDecay")))):
    with ZipFile(GAME / "gamedata" / "uncompiled_lua.old") as archive:
        for unit, names in groups:
            source = archive.read(f"uncompiled/lua/sim/{unit}.lua").replace(b"\r", b"")
            for name in names:
                match = re.search(rb"(?ms)^([ \t]+)" + name.encode() +
                                  rb"\s*=\s*function\b.*?^\1end,", source)
                if not match:
                    raise ValueError(f"Missing {unit}.{name}")
                yield match[0]


def compare(count, name="wreckage", methods=None, data=None):
    def run(arch):
        return subprocess.check_output(
            [BUILD / f"{arch}_{name}.exe", str(count), GAME / "bin" / "SupremeCommander2.exe",
             path, *(["--input"] if data is not None else [])], cwd=BUILD, input=data, timeout=120)

    with TemporaryDirectory(dir=BUILD) as directory:
        path = Path(directory) / "members.lua"
        path.write_bytes(b"\n".join(members() if methods is None else methods))
        original, port = run("orig32"), run("port64")
    if original != port:
        for row, (a, b) in enumerate(zip(original.splitlines(), port.splitlines())):
            if a != b:
                start = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
                raise AssertionError((row, start, a[start:start+96], b[start:start+96]))
        raise AssertionError(f"Mismatched {name} byte counts")
    return port


def value(word):
    return struct.unpack("<f", struct.pack("<I", int(word, 16)))[0]


def main():
    count = 384
    trace = compare(count)
    lines = trace.splitlines()[-count:]
    if len(lines) != count:
        raise AssertionError("Incomplete run")
    totals = Counter()
    for i, line in enumerate(lines):
        prefix, result = line.split(b" [setup:", 1)
        fields = prefix.split()
        if i % 11 == 4:
            if fields[0] != b"0" or b"/none" not in result:
                raise AssertionError((i, line))
            totals["absent"] += 1
            continue
        if fields[0] != b"1" or b"/factory/" not in result:
            raise AssertionError((i, line))
        actual = tuple(map(value, fields[8:11]))
        expected = ((7.25 + i % 51) * .125 * (i % 9),
                    (13.125 + i % 31) * .25 * ((i+1) % 7),
                    (1.5 + i % 23) * .0625 * (1 + i % 13))
        if actual != expected:
            raise AssertionError((i, actual, expected))
        layer = re.search(rb"/(Land|Seabed|Water)", result)
        if not layer:
            raise AssertionError((i, result))
        name = layer[1].decode()
        intended = ("Land", "Seabed", "Land", "Water")[i % 4]
        if name != intended or fields[1:5] != [b"2ff00000", b"0", format(math.ceil(expected[0]), "x").encode(), b"0"]:
            raise AssertionError((i, line))
        health = min(100, 12.5 * (1 + i % 11))
        if tuple(map(value, fields[11:16])) != (health, 100, *([.5 + .25 * (i % 5)] * 3)):
            raise AssertionError((i, fields[11:16]))
        height = 9 if name == "Water" else (128 + i % 223) / 128
        if value(fields[21]) != height + .375:
            raise AssertionError((i, value(fields[21]), height + .375))
        totals[name] += 1
    print(f"Matched {len(lines)} original-script runs, {len(trace):,} bytes, {dict(totals)}")


if __name__ == "__main__":
    main()
