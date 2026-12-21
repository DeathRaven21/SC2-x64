"""Compare SCM index and formatted vertex data using memory-backed GAL buffers."""
from check_sca import compare, record, resources
from check_scm import checked_mesh


def main():
    total = vertex_total = index_total = records = 0
    payload = bytearray()
    for _, name, data in resources(".scm"):
        _, _, vertices, indices = checked_mesh(data)
        vertex_total += vertices
        index_total += indices
        payload += record(name, data, False)
        records += 1
        total += 1
        if len(payload) >= 12 << 20:
            compare("scmbuffers", payload, records)
            payload.clear()
            records = 0
    if records:
        compare("scmbuffers", payload, records)
    if not total:
        raise ValueError("No meshes")
    print(f"Matched {total} meshes, {vertex_total:,} vertices and "
          f"{index_total:,} indices in both D3D9 and D3D10 layouts")


if __name__ == "__main__":
    main()
