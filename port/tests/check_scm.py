"""Validate and compare supplied SCM meshes without starting a game or renderer."""
import struct
from collections import Counter

from check_sca import compare, record, resources


def checked_mesh(data):
    (tag, version, skel, weighted, vertices, weights, n, indices, count,
     _, _, bones, materials, groups) = struct.unpack_from("<4s13I", data)
    if tag != b"MODL" or version not in (3, 5, 7, 8) or data[60:64] != b"NAME":
        raise ValueError("Unexpected mesh header")
    if not (1 <= weighted <= bones <= 256 and 1 <= n <= 65536 and 0 < count <= 6 << 20):
        raise ValueError("Unexpected geometry count")

    def section(start, length, marker):
        if start < 64 or start + length > len(data) or data[start-4:start] != marker:
            raise ValueError(f"Invalid {marker} section")

    section(skel, 108 * bones, b"SKEL")
    section(vertices, 68 * n, b"VTXL")
    section(indices, 2 * count, b"TRIS")
    if weights:
        section(weights, 4 * n, b"XTRA")
    if version > 5:
        section(materials, 20 * groups, b"MATS")
    cursor = 64
    for i in range(bones):
        cursor = data.index(0, cursor, skel) + 1
        parent, = struct.unpack_from("<i", data, skel + i * 108 + 96)
        if not -1 <= parent < i:
            raise ValueError("Invalid parent ordering")
    for lane in range(4 if weights else 1):
        ids = data[vertices + 64 + lane:vertices + n * 68:68]
        if not lane:
            if max(ids) >= bones:
                raise ValueError("Invalid primary bone")
        else:
            values = data[weights + lane:weights + 4 * n:4]
            if any(index >= bones and value for index, value in zip(ids, values)):
                raise ValueError("Invalid weighted bone")
    if max(struct.unpack_from(f"<{count}H", data, indices)) >= n:
        raise ValueError("Invalid triangle index")
    return version, bones, n, count


def main():
    versions = Counter()
    bone_total = vertex_total = index_total = 0
    payload = bytearray()
    records = 0
    for archive, name, data in resources(".scm"):
        version, bones, vertices, indices = checked_mesh(data)
        versions[version] += 1
        bone_total += bones
        vertex_total += vertices
        index_total += indices
        payload += record(name, data, False)
        records += 1
        if len(payload) >= 16 << 20:
            compare("scm", payload, records)
            payload.clear()
            records = 0
    if records:
        compare("scm", payload, records)
    if not versions:
        raise ValueError("No meshes")
    print(f"Matched {sum(versions.values())} meshes, {bone_total:,} bones, "
          f"{vertex_total:,} vertices and {index_total:,} indices")
    print(f"Versions {dict(versions)}")


if __name__ == "__main__":
    main()
