"""Compare all v7 BDF files in the supplied game's readable SCD archives in memory."""
import struct
import subprocess
import zipfile
import zlib
from contextlib import ExitStack
from pathlib import Path

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
GAME = PORT.parents[1] / "SC2 Game Copy"


def validate(b):
    # Only pass well-formed data to the 32-bit loader. Check its section,
    # decompression and pointer bounds independently before either call.
    magic, version, _, _, length, total, k, n = struct.unpack_from("<4s7I", b)
    pos = 32 + (((k + n) * 4 + 31) & ~31)
    if (magic, version) != (b"MFDB", 7) or n == 0 or pos + length > len(b) or total > 256 << 20:
        raise ValueError("unsupported header")
    inflater = zlib.decompressobj()
    # If a final read carries only the zlib trailer, the old loader goes
    # past the declared section table. Compare those cases independently.
    cut = ((length - 1) // 8192) * 8192 if length else 0
    prefix = inflater.decompress(b[pos:pos + cut], total + 1)
    trailer_only = len(prefix) == total and not inflater.eof
    suffix = inflater.decompress(b[pos + cut:pos + length], max(1, total + 1 - len(prefix)))
    raw = prefix + suffix
    del prefix
    if not inflater.eof or len(raw) != total:
        raise ValueError("wrong output size")
    table = struct.unpack_from(f"<{k + n}I", b, 32)
    starts = table[k:] + (total,)
    if starts[0] or any(a >= b for a, b in zip(starts, starts[1:])):
        raise ValueError("invalid section bounds")
    i = 0
    for off in table[:k]:
        while i < n and off >= starts[i + 1]:
            i += 1
        if i == n or not starts[i] <= off <= starts[i + 1] - 4:
            raise ValueError("pointer slot outside section")
        target, = struct.unpack_from("<I", raw, off)
        if target != 0xffffffff and target > starts[i + 1] - starts[i]:
            raise ValueError("pointer target outside section")
    reference = []
    if trailer_only:
        for a, b in zip(starts, starts[1:]):
            digest = 14695981039346656037
            for value in raw[a:b]:
                digest = ((digest ^ value) * 1099511628211) & 0xffffffffffffffff
            reference.append(f"section{len(reference)}={b-a},{digest:016x}".encode())
    return total, k, n, reference


def run(proc, b):
    proc.stdin.write(struct.pack("<I", len(b)))
    proc.stdin.write(b)
    proc.stdin.flush()
    line = proc.stdout.readline()
    if not line.endswith(b" OK\r\n") and not line.endswith(b" OK\n"):
        raise RuntimeError(f"{proc.args[0]} failed {proc.poll()} {line[-160:]!r}")
    return line


def main():
    count = size = refs = sections = independent = 0
    with ExitStack() as stack:
        port, original = [stack.enter_context(subprocess.Popen(
            [str(BUILD / f"{name}_bdf.exe"), "--archives"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for name in ("port64", "orig32")]
        for path in sorted((GAME / "gamedata").glob("*.scd")):
            if not path.is_file() or not zipfile.is_zipfile(path):
                continue
            with zipfile.ZipFile(path) as archive:
                for entry in archive.infolist():
                    if not entry.filename.lower().endswith(".bdf"):
                        continue
                    try:
                        b = archive.read(entry)
                        total, k, n, reference = validate(b)
                        a = run(port, b)
                        if reference:
                            if [word for word in a.split() if word.startswith(b"section")] != reference:
                                raise ValueError(f"independent check failed {a[-220:]!r}")
                            independent += 1
                            print(f"Verified trailer separately in {path.name} / {entry.filename}", flush=True)
                        else:
                            z = run(original, b)
                            if a != z:
                                raise ValueError(f"different transcripts {a[-220:]!r} {z[-220:]!r}")
                    except Exception as exc:
                        raise RuntimeError(f"{path.name} / {entry.filename}") from exc
                    count += 1
                    refs += k
                    size += total
                    sections += n
                    if count % 100 == 0:
                        print(f"{count} files checked", flush=True)
        for proc in (port, original):
            proc.stdin.close()
            if proc.wait() != 0:
                raise RuntimeError(f"{proc.args[0]} exited with {proc.returncode}")
    if not count:
        raise RuntimeError("no BDF assets found")
    print(f"Matched {count-independent} against SC2 and {independent} independently")
    print(f"Checked {count} files, {sections} sections, {refs} pointer slots, {size} bytes")


if __name__ == "__main__":
    main()
