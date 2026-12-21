"""Exercise the supplied table of contents and member lookups through disk code."""
from contextlib import ExitStack
import struct
import subprocess
import zipfile
import zlib
from check_diskread import BUILD, GAME, read_member


def catalog():
    bdf = (GAME / "toc.win.bdf").read_bytes()
    tag, version, _, _, size, end, slots, sections = struct.unpack_from("<4s7I", bdf)
    if tag != b"MFDB" or version != 7 or sections != 1:
        raise ValueError("Unexpected BDF header")
    start = 32 + (((slots + 1) * 4 + 31) & ~31)
    raw = zlib.decompress(bdf[start:start + size])
    if len(raw) != end:
        raise ValueError("Unexpected BDF output size")
    version, ndir, directories, nzip, archives, count, files = struct.unpack_from("<7I", raw)
    if version != 1:
        raise ValueError("Unexpected TOC version")

    def text(offset):
        return raw[offset:raw.index(b"\0", offset)].decode("ascii")

    def names(offset, count):
        return [text(pos) for pos in struct.unpack_from(f"<{count}I", raw, offset)]

    paths, packages = names(directories, ndir), names(archives, nzip)
    for i in range(count):
        directory, file, flags, archive, member, size = struct.unpack_from("<6I", raw, files + 24*i)
        path = f"/{paths[directory]}/{text(file)}"
        yield i, path, flags, packages[archive] if archive != 0xffffffff else None, member, size


def compare():
    request = bytearray()
    expected = bytearray()

    def emit(data):
        if isinstance(data, str):
            data = data.encode("ascii")
        expected.extend(struct.pack("<I", len(data)))
        expected.extend(data)

    count = total = reads = 0
    with ExitStack() as stack:
        zips = {}
        for name in ("fonts", "ui"):
            f = stack.enter_context(zipfile.ZipFile(GAME / "gamedata" / (name + ".scd")))
            zips["gamedata\\" + name + ".scd"] = f
        for i, path, flags, archive, member, size in catalog():
            data = archive in zips
            request.extend((("+" if data else "-") + path + "\n").encode("ascii"))
            if archive:
                emit(f"#{i:08x}[{path}]")
                emit(path)
            else:
                name = path
                if flags & 1:
                    stem, dot, ext = name.rpartition(".")
                    name = stem + ".win" + dot + ext
                emit(("../../../sc2 game copy" + name).replace("/", "\\"))
                emit("")
            emit(struct.pack("<IIQ", 6 if archive else 0, size, 0))
            if data:
                z = zips[archive]
                contents = read_member(z, z.infolist()[member])
                if len(contents) != size:
                    raise ValueError(f"TOC size mismatch in {path}")
                emit(contents)
                total += size
                reads += 1
            count += 1
    for arch in ("orig32", "port64"):
        result = subprocess.run([str(BUILD / f"{arch}_diskcatalog.exe"), "--archives"],
                                cwd=BUILD, input=request, stdout=subprocess.PIPE, check=True)
        if result.stdout != expected:
            pos = next((i for i, pair in enumerate(zip(result.stdout, expected))
                        if pair[0] != pair[1]), min(len(result.stdout), len(expected)))
            raise ValueError(f"{arch} mismatch at byte {pos}")
    print(f"{count:,} TOC paths, {reads} member reads, {total:,} uncompressed bytes matched")


if __name__ == "__main__":
    compare()
