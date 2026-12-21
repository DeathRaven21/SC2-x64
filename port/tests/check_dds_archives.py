"""Check the compressed top level in each supplied DDS using both standalone runners."""
from contextlib import ExitStack
from pathlib import Path
import argparse
import copy
import struct
import subprocess
import zipfile
import zlib

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
GAME = PORT.parents[1] / "SC2 Game Copy"


def open_member(archive, entry):
    try:
        return archive.open(entry)
    except zipfile.BadZipFile as exc:
        # SC2's textures.scd uses forward slashes in its directory but
        # backslashes in local headers. Leave ZipFile's other checks intact.
        if "File name in directory" not in str(exc):
            raise
        local = copy.copy(entry)
        local.orig_filename = local.orig_filename.replace("/", chr(92))
        return archive.open(local)


def files():
    for path in sorted((GAME / "gamedata").glob("*.scd")):
        if not path.is_file() or not zipfile.is_zipfile(path):
            continue
        with zipfile.ZipFile(path) as archive:
            for entry in archive.infolist():
                if entry.filename.lower().endswith(".dds"):
                    with open_member(archive, entry) as f:
                        yield f"{path.name} / {entry.filename}", f, (entry.file_size, entry.CRC)
    for path in sorted(GAME.rglob("*.dds")):
        if path.is_file() and path.resolve().is_relative_to(GAME):
            with path.open("rb") as f:
                yield str(path.relative_to(GAME)), f, None


def check(name, f, runners):
    header = f.read(128)
    if len(header) != 128:
        raise ValueError(f"short DDS header in {name}")
    size = 0
    expected = (111, 222, 0)
    if header[:4] == b"DDS " and header[84:88] == b"DXT5":
        h, w = struct.unpack_from("<II", header, 12)
        size = ((w + 3) // 4) * ((h + 3) // 4) * 16
        if not (0 < w <= 65536 and 0 < h <= 65536 and 128 + size <= 128 << 20):
            raise ValueError(f"unsafe dimensions in {name}")
        expected = (w, h, size)
    data = f.read(size) if size else b""
    if len(data) != size:
        raise ValueError(f"truncated top level in {name}")
    # Consume the rest so zipfile also checks the full file's CRC.
    while f.read(256 << 10):
        pass
    for runner in runners:
        # Both runners compare every output byte to the input before replying.
        runner.stdin.write(struct.pack("<I", 128 + size))
        runner.stdin.write(header)
        runner.stdin.write(data)
        runner.stdin.flush()
        result = tuple(map(int, runner.stdout.readline().split()))
        if result != expected:
            raise ValueError(f"{runner.args[0]} returned {result} for {name}, expected {expected}")
    return size


def main():
    count = matches = total = 0
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--strict", action="store_true", help="also fail for unreadable duplicate inputs")
    args = parser.parse_args()
    errors = []
    verified = {}
    with ExitStack() as stack:
        runners = [stack.enter_context(subprocess.Popen(
            [str(BUILD / f"{arch}_dxt5.exe"), "--archives"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for arch in ("port64", "orig32")]
        for name, f, signature in files():
            try:
                size = check(name, f, runners)
            except (zlib.error, zipfile.BadZipFile, EOFError) as ex:
                errors.append((name, signature, str(ex)))
                continue
            if signature:
                verified.setdefault(signature, name)
            count += 1
            matches += bool(size)
            total += size
            if count % 1000 == 0:
                print(f"{count:,} DDS files checked, {matches:,} DXT5", flush=True)
        for runner in runners:
            runner.stdin.close()
            if runner.wait() != 0:
                raise RuntimeError(f"{runner.args[0]} failed at exit")
    missing = 0
    for name, signature, error in errors:
        print(f"UNREADABLE {name} ({error})")
        if signature in verified:
            print(f"  Matching size and CRC-32 {signature[1]:08x} checked in {verified[signature]}")
        else:
            missing += 1
    if missing or (args.strict and errors):
        raise RuntimeError(f"{len(errors)} unreadable inputs, {missing} without a verified size/CRC match")
    if not matches:
        raise RuntimeError("no DXT5 files found")
    print(f"PASS {count:,} readable files, {len(errors)} unreadable duplicates, {matches:,} DXT5, {count-matches:,} skipped by both readers, "
          f"{total:,} compressed bytes matched per build")


if __name__ == "__main__":
    main()
