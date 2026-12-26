"""Verify frame transfers on the two players, with AA off and at 4x."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct


SIZE = (1280, 768)
HEADER = struct.Struct("<2sIHHIIiiHHIIiiII")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def rgb(path, size):
    raw = path.read_bytes()
    area = size[0] * size[1]
    if len(raw) not in (54 + area * 4, 56 + area * 4):
        raise ValueError(f"{path.name} has the wrong byte count")
    head = HEADER.unpack_from(raw)
    if (head[:11] != (b"BM", len(raw), 0, 0, 54, 40, *size, 1, 32, 0)
            or head[11] not in (0, area * 4)):
        raise ValueError(f"{path.name} needs a 32-bit uncompressed PC bitmap at {size}")
    # Both images are bottom-up. Ignore the unused high byte of X8R8G8B8.
    data = raw[54:54 + area * 4]
    return b"".join(data[i::4] for i in (2, 1, 0))


def pc(folder, aa, size=SIZE):
    raw = (folder / "original.log").read_bytes()
    lines = raw.decode("utf-8", "replace").splitlines()
    events = [s for s in lines if s.startswith(("info: SC2PIX ", "info: CloseConnector"))]
    if (events != [f"info: SC2PIX OPTIONS 1024,768,60 {aa << 5} 0",
                   "info: SC2PIX DUMP true nil", "info: SC2PIX DUMP true nil",
                   "info: SC2PIX DONE", "info: CloseConnector"]
            or lines.count("info: SC2PAIR SEED 73531") != 1
            or not any("/maps/sc2_mp_001/sc2_mp_001.scmap" in s.lower() for s in lines)):
        raise ValueError(f"{folder.name} lacks one complete seeded PC capture at {aa} samples")
    frames = sorted(folder.glob("SCFrame_*.bmp"))
    if (len(frames) != 2 or {f.stem[-6:] for f in frames} != {"_00000", "_00001"}
            or len(list(folder.glob("SCFrame_*.bmp.b0_*"))) != 2):
        raise ValueError("Expected two numbered PC frames and their primary back buffers")
    hashes = []
    for frame in frames:
        back = frame.with_name(f"{frame.name}.b0_a{aa:02d}")
        if not back.is_file():
            raise ValueError(f"{frame.name} lacks a physical {aa}-sample back buffer")
        scene = rgb(frame, size)
        shown = rgb(back, size)
        area = size[0] * size[1]
        if all(scene[i:i+area].count(scene[i]) == area for i in range(0, len(scene), area)):
            raise ValueError(f"{frame.name} is blank")
        if scene != shown:
            pixel = next(i for i, (a, b) in enumerate(zip(scene, shown)) if a != b) % (len(scene) // 3)
            y, x = divmod(pixel, size[0])
            raise ValueError(f"{frame.name} differs from the back buffer at ({x}, {size[1]-1-y})")
        hashes.append(digest(scene))
    if hashes[0] == hashes[1]:
        raise ValueError("The PC capture repeated the same frame")
    return {"log_sha256": digest(raw), "paired_rgb_sha256": hashes,
            "equal_pixels": size[0] * size[1] * len(hashes)}


def native(path, aa, size=SIZE):
    raw = path.read_bytes()
    lines = [s for s in raw.decode("utf-8", "replace").splitlines() if s]
    dimensions = "%dx%d" % size
    total = size[0] * size[1]
    swap = f"Physical swap interval 2147483648 samples {aa} quality 0"
    reset = "Display loss, retry, native reset and restore passed"
    save = "PC saved sc2_mp_001 tick 30"
    if ([s for s in lines if s.startswith("Physical swap ")] != [swap]
            or [s for s in lines if s.startswith("Player window ")] != [f"Player window {dimensions}"]
            or lines.count(reset) != 1 or lines.count(save) != 1
            or not any("armies 2 seed 73531" in s for s in lines)
            or any(re.search(r"callback_errors [1-9]|fatal [1-9]|retrying without AA|Window and scene differ",
                             s) for s in lines)):
        raise ValueError(f"Unexpected x64 skirmish or display settings at {aa} samples")
    # Render(true) compares the actual RGB vectors in process and aborts on
    # any difference. Its two readbacks bracketed here must both finish.
    i = lines.index(reset)
    if i < 2 or i + 3 >= len(lines) or lines.index(save) <= i + 3:
        raise ValueError("Incomplete x64 reset")
    for pair in (lines[i-2:i], lines[i+1:i+3]):
        if pair[0] != pair[1] or not re.fullmatch(
                rf"Rendered {dimensions} coverage {total} colors [1-9]\d*", pair[0]):
            raise ValueError("Missing matching x64 scene and back-buffer reads")
    result = re.fullmatch(rf"Display restored tick 30 same pixels (\d+) of {total}", lines[i+3])
    if not result or not total * 995 // 1000 <= int(result[1]) <= total:
        raise ValueError("Missing or invalid x64 across-reset stability check")
    return {"log_sha256": digest(raw), "equal_pixels": 2 * total,
            "changed_across_reset": total - int(result[1])}


def compare(off, msaa, player):
    runs = []
    for aa, folder in ((0, off), (4, msaa)):
        runs.append({"samples": aa, "pc": pc(folder, aa),
                     "x64": native(player / str(aa) / "report.log", aa)})
    return {"check": "Each renderer transfers its own resolved RGB to its own back buffer",
            "dimensions": list(SIZE), "runs": runs}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("off", "msaa", "player"):
        parser.add_argument(arg, type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    try:
        result = compare(args.off, args.msaa, args.player)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    text = json.dumps(result, indent=2)
    if args.report:
        args.report.write_text(text + "\n", encoding="utf-8")
    print(text)


if __name__ == "__main__":
    main()
