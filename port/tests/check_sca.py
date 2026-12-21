"""Compare SCA resources with the original loader, without running game scripts."""
import math
import struct
import subprocess
import zipfile
from collections import Counter

from check_dds_archives import BUILD, GAME, open_member


def resources(extension):
    for path in sorted((GAME / "gamedata").glob("*.scd")):
        if not path.is_file() or not path.resolve().is_relative_to(GAME) or not zipfile.is_zipfile(path):
            continue
        with zipfile.ZipFile(path) as archive:
            for entry in archive.infolist():
                if not entry.filename.lower().endswith(extension):
                    continue
                if not 36 <= entry.file_size <= 32 << 20:
                    raise ValueError(f"Unexpected size for {entry.filename}")
                with open_member(archive, entry) as f:
                    data = f.read()
                if len(data) != entry.file_size:
                    raise ValueError(f"Incomplete {entry.filename}")
                yield path.name, entry.filename, data


def compare(test, payload, records):
    def run(arch):
        return subprocess.run([str(BUILD / f"{arch}_{test}.exe"), "--input"], cwd=BUILD,
                              input=payload, stdout=subprocess.PIPE, check=True).stdout
    original = run("orig32")
    native = run("port64")
    if native != original:
        for i, (a, b) in enumerate(zip(native, original)):
            if a != b:
                raise ValueError(f"{test} first difference at {i}, {a} != {b}")
        raise ValueError(f"{test} output lengths differ")
    if len(native) < records:
        raise ValueError(f"{test} missing records")
    print(f"{test} matched {records} records, {len(native):,} transcript bytes")


def check_tracks(data, start, bones):
    offset = start + 28
    for _ in range(bones):
        count, = struct.unpack_from("<I", data, offset)
        offset += 4
        if count < 2 or offset + 32 * count > len(data):
            raise ValueError("Invalid sparse track")
        for i in range(count):
            time, = struct.unpack_from("<f", data, offset + 32 * i)
            if not math.isfinite(time) or time < 0:
                raise ValueError("Invalid key time")
        offset += count * 32


def checked_case(data):
    signature, version, frames, seconds, bones, names, links, start, stride = struct.unpack_from("<4sIIf5I", data)
    if signature != b"ANIM" or version not in (5, 7, 8, 101) or bones > 4096 or frames > 65536:
        raise ValueError("Unexpected animation header")
    if stride != 28 * bones + 8 or data[names-4:names] != b"NAME" or not math.isfinite(seconds):
        raise ValueError("Unexpected animation stride or names")
    end = names
    for _ in range(bones):
        end = data.index(0, end, links) + 1
    diagnostic = None
    if data[links-4:links] != b"LINK" or data[start-4:start] != b"DATA":
        # Some v101 headers describe tightly packed names, links and data,
        # while the actual markers and payloads are on subsequent 32-byte
        # boundaries. Check both padding runs before making a diagnostic
        # image in memory. The runtime and primary test use the original.
        if version != 101 or links != end + 4 or start != links + 4 * bones + 4:
            raise ValueError("Unrecognized section layout")
        def aligned_section(after, marker):
            payload = (after + 4 + 32) & -32
            if data[after:payload-4] != b"\xbb" * (payload-4-after) or data[payload-4:payload] != marker:
                raise ValueError("Invalid section marker or padding")
            return payload
        links = aligned_section(end, b"LINK")
        start = aligned_section(links + 4 * bones, b"DATA")
        diagnostic = bytearray(data)
        struct.pack_into("<II", diagnostic, 24, links, start)
    if not (36 <= names < links <= links + 4 * bones <= start < len(data)):
        raise ValueError("Invalid section boundaries")
    for i in struct.unpack_from(f"<{bones}i", data, links):
        if i < -1 or i >= bones:
            raise ValueError("Parent index out of range")
    if version > 100:
        check_tracks(data, start, bones)
    elif start + 28 + frames * stride > len(data):
        raise ValueError("Truncated dense frames")
    return version, diagnostic


def record(name, data, sample):
    name = name.encode()
    return struct.pack("<3I", len(name), len(data), int(sample)) + name + data


def mounted(test, entries):
    total = 0
    for archive, files in entries.items():
        # ToVirtual strips ".win". Resolve searches for the literal name
        # first, then the platform-specific fallback. Some archives ship both.
        virtual = {}
        for name, data in files:
            path = "/" + name.replace("\\", "/").lstrip("/").lower()
            canonical = path.replace(".win.", ".")
            if canonical == path or canonical not in virtual:
                virtual[canonical] = data
        names = "".join(name + "\n" for name in virtual)
        expected = b"".join(struct.pack("<I", len(data)) + data for data in virtual.values())
        native = subprocess.run([str(BUILD / f"port64_{test}.exe"), "--archives",
                                 str(GAME / "gamedata" / archive)], cwd=BUILD, input=names.encode(),
                                stdout=subprocess.PIPE, check=True).stdout
        if native != expected:
            raise ValueError(f"VFS archive round trip mismatch in {archive}")
        total += len(virtual)
    print(f"{test} reloaded {total} records through mounted search paths")


def main():
    original = bytearray()
    diagnostic = bytearray()
    totals, stale = Counter(), Counter()
    entries = {}
    for archive, name, data in resources(".sca"):
        version, candidate = checked_case(data)
        original += record(name, data, version > 100 and candidate is None)
        totals[archive] += 1
        entries.setdefault(archive, []).append((name, data))
        if candidate is not None:
            diagnostic += record(name, candidate, True)
            stale[archive] += 1
    if not totals:
        raise ValueError("No animations")
    compare("sca", original, sum(totals.values()))
    mounted("scafactory", entries)
    for archive in totals:
        print(f"{archive} has {stale[archive]} stale offset pairs in {totals[archive]} files")
    if stale:
        print("Separate diagnostic using aligned offsets in memory only")
        compare("sca", diagnostic, sum(stale.values()))


if __name__ == "__main__":
    main()
