"""Compare bind poses or simulation attachment transforms on all supplied meshes."""
import argparse
from check_sca import compare, record, resources
from check_scm import checked_mesh


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--entities", action="store_true", help="Check entity poses, attachments and targets")
    mode.add_argument("--units", action="store_true", help="Check unit mesh changes and pose initialization")
    args = parser.parse_args()
    test = "unitmesh" if args.units else "entitypose" if args.entities else "anipose"
    count = bone_count = records = 0
    payload = bytearray()
    for _, name, data in resources(".scm"):
        _, bones, _, _ = checked_mesh(data)
        bone_count += bones
        payload += record(name, data, False)
        records += 1
        count += 1
        if len(payload) >= 16 << 20:
            compare(test, payload, records)
            payload.clear()
            records = 0
    if records:
        compare(test, payload, records)
    if not count:
        raise ValueError("No meshes")
    print(f"{test} matched {count:,} meshes with {bone_count:,} bones")


if __name__ == "__main__":
    main()
