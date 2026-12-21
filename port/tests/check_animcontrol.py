"""Read-only SC2 clip sampling on all validated key streams and paired meshes."""
import struct
from collections import Counter

from check_sca import checked_case, compare, resources
from check_scm import checked_mesh


def animations():
    pairs = {}
    by_mesh = {}
    for archive, name, data in resources(".scm"):
        _, bones, _, _ = checked_mesh(data)
        start, = struct.unpack_from("<I", data, 8)
        names = data[64:start-4].split(b"\0")[:bones]
        pairs[archive, name] = set(names)
    for archive, name, data in resources(".sca"):
        version, diagnostic = checked_case(data)
        frames, duration, bones, start = struct.unpack_from("<IfII", data, 8)
        if not (frames and duration > 0 and 0 < bones <= 4096):
            raise ValueError("Invalid frame or track count")
        names = set(data[start:].split(b"\0", bones)[:bones])
        # Select a deterministic test partner by overlap only. The game picks
        # partners from blueprints and can share animations across meshes.
        score, key = max((len(names & m), key) for key, m in pairs.items())
        by_mesh.setdefault(key, []).append((archive, name, data, diagnostic, score, bones, version))
    for archive, name, data in resources(".scm"):
        for clip in by_mesh.pop((archive, name), []):
            yield (name, data), clip
    if by_mesh:
        raise ValueError("Unresolved mesh pair")


def record(clip, data, mesh, geometry, valid):
    a, b = clip.encode(), mesh.encode()
    return struct.pack("<5I", len(a), len(data), len(b), len(geometry), int(valid)) + a + data + b + geometry


def main():
    payload = [bytearray(), bytearray()]
    records = [0, 0]
    stats = Counter()
    for (mesh, geometry), (_, clip, data, diagnostic, score, count, version) in animations():
        valid = diagnostic is None
        stats["clips"] += 1
        stats["sparse" if version > 100 else "dense"] += 1
        stats["valid"] += int(valid)
        stats["valid tracks"] += count if valid else 0
        if valid:
            stats["full" if score == count else "partial" if score else "no match"] += 1
        for i, image in enumerate((data, diagnostic)):
            if image is None:
                continue
            payload[i] += record(clip, image, mesh, geometry, valid or i == 1)
            records[i] += 1
            if len(payload[i]) >= 12 << 20:
                compare("animcontrol", payload[i], records[i])
                payload[i].clear()
                records[i] = 0
    for i in range(2):
        if records[i]:
            compare("animcontrol", payload[i], records[i])
    if not stats["valid"]:
        raise ValueError("No animations")
    print(dict(stats))
    print(f"{stats['clips']-stats['valid']} stale offset pairs guarded in primary input, "
          "also compared after diagnostic-only alignment in memory")


if __name__ == "__main__":
    main()
