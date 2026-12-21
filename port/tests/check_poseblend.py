"""Compare pose blending, skeletal LOD and skin matrices for safe SCA/SCM pairs."""
import struct
from collections import Counter

from check_animcontrol import animations, record
from check_sca import compare


def main():
    stats = Counter()
    payload = bytearray()
    records = 0
    for (mesh, geometry), (_, clip, data, diagnostic, score, tracks, _) in animations():
        # Never send stale declared key offsets to the x86 sampler.
        if diagnostic is not None:
            stats["stale offsets skipped"] += 1
            continue
        stats["clips"] += 1
        stats["full" if score == tracks else "partial" if score else "no match"] += 1
        stats["bones"] += struct.unpack_from("<I", geometry, 44)[0]
        payload += record(clip, data, mesh, geometry, True)
        records += 1
        if len(payload) >= 12 << 20:
            compare("poseblend", payload, records)
            payload.clear()
            records = 0
    if records:
        compare("poseblend", payload, records)
    if not stats["clips"]:
        raise ValueError("No animations")
    print(dict(stats))


if __name__ == "__main__":
    main()
