"""A bounded, names-only search-path fixture for mesh postload comparisons."""
import struct
import zipfile
from check_dds_archives import GAME


def mesh_manifest():
    names = set()
    size = 4

    def add(path):
        nonlocal size
        path = path.replace("\\", "/").lstrip("/").lower()
        if not path.endswith((".dds", ".scm")):
            return
        name = ("/" + path).encode("utf-8")
        if name in names:
            return
        size += len(name) + 4
        if len(name) > 4096 or b"\0" in name or len(names) >= 65536 or size > (16 << 20):
            raise ValueError("invalid or oversize mesh manifest")
        names.add(name)

    for path in sorted((GAME / "gamedata").glob("*.scd")):
        if path.is_file() and path.resolve().is_relative_to(GAME) and zipfile.is_zipfile(path):
            with zipfile.ZipFile(path) as archive:
                for entry in archive.infolist():
                    add(entry.filename)
    packed = len(names)
    for path in GAME.rglob("*"):
        if path.suffix.lower() in (".dds", ".scm") and path.is_file() and path.resolve().is_relative_to(GAME):
            add(path.relative_to(GAME).as_posix())

    print(f"Mesh search fixture has {packed:,} archive names and {len(names)-packed:,} additional loose names")
    output = bytearray(struct.pack("<I", len(names)))
    for name in sorted(names):
        output.extend(struct.pack("<I", len(name)))
        output.extend(name)
    return output
