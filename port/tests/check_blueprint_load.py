"""Compare reflected blueprint records in the two local test VMs."""
import argparse
import collections
from contextlib import ExitStack
import struct
import subprocess
from blueprint_data import BUILD, blueprints, pack_record


SUITES = {
    "unitbp": ("UnitBlueprint",),
    "meshbp": ("MeshBlueprint",),
    "physicalbp": ("PropBlueprint", "ProjectileBlueprint"),
    "skirmishbp": tuple(
        f"Skirmish{kind}Blueprint"
        for kind in ("Item", "Engineer", "Factory", "Form", "Response", "Base", "Archetype")
    ),
    "entitybp": ("PropBlueprint", "ProjectileBlueprint", "UnitBlueprint"),
    "platoonbp": ("PlatoonBlueprint",),
    "effectbp": ("EmitterBlueprint", "TrailEmitterBlueprint", "BeamBlueprint"),
}


def run(suite, limit):
    counts = collections.Counter()
    failed = collections.Counter()
    size = 0
    with ExitStack() as resources:
        runners = []
        for prefix in ("orig32", "port64"):
            exe = BUILD / f"{prefix}_{suite}.exe"
            runner = subprocess.Popen([exe, "--input"], cwd=BUILD, stdin=subprocess.PIPE,
                                      stdout=subprocess.PIPE, creationflags=subprocess.CREATE_NO_WINDOW)
            runners.append(resources.enter_context(runner))
        if suite == "meshbp":
            from mesh_manifest import mesh_manifest
            manifest = mesh_manifest()
            for proc in runners:
                proc.stdin.write(manifest)
                proc.stdin.flush()
        if suite == "unitbp":
            from unit_records import units
            records = units()
        else:
            records = blueprints()
        for path, kind, fields in records:
            if kind not in SUITES[suite] or (limit and counts[kind] >= limit):
                continue
            record = pack_record(path, kind, fields)
            results = []
            for proc in runners:
                proc.stdin.write(record)
                proc.stdin.flush()
                header = proc.stdout.read(4)
                if len(header) != 4:
                    raise RuntimeError(f"missing result from {proc.args[0]} for {path}")
                length, = struct.unpack("<I", header)
                if not 0 < length <= 32 << 20:
                    raise RuntimeError(f"invalid record size from {proc.args[0]} for {path}")
                result = proc.stdout.read(length)
                if len(result) != length:
                    raise RuntimeError(f"short record from {proc.args[0]} for {path}")
                results.append(result)
            a, b = results
            if a != b:
                offset = next((i for i, pair in enumerate(zip(a, b)) if pair[0] != pair[1]), min(len(a), len(b)))
                span = slice(max(0, offset - 60), offset + 30)
                raise ValueError(f"mismatch in {path} at {offset}: {a[span]!r} vs {b[span]!r}")
            if a[:4] != struct.pack('<I', 1):
                failed[kind] += 1
            size += len(a)
            counts[kind] += 1
        for proc in runners:
            proc.stdin.close()
            if proc.stdout.read(1) or proc.wait():
                raise RuntimeError(f"abnormal end of {proc.args[0]}")
    if not counts:
        raise ValueError(f"no supplied records for {suite}")
    for name, n in sorted(counts.items()):
        print(f"{name} {n} ({failed[name]} reported an invalid field)")
    print(f"{suite} matched {sum(counts.values()):,} records and {size:,} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("suite", choices=SUITES)
    parser.add_argument("--limit", type=int, help="maximum records per constructor")
    args = parser.parse_args()
    if args.limit is not None and args.limit <= 0:
        parser.error("limit must be positive")
    run(args.suite, args.limit)
