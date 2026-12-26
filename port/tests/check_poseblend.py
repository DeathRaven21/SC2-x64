"""Compare pose blending, skeletal LOD and skin matrices for safe SCA/SCM pairs."""
import argparse
import hashlib
import struct
import subprocess
import zipfile
from collections import Counter

from check_animcontrol import animations, record
from check_dds_archives import BUILD, GAME, open_member
from check_sca import checked_case, compare
from check_scm import checked_mesh


# Three UCB0021 scaffolds each have six drone emitters. The reference is
# the observed x64 position minus first-tick velocity for each drone,
# ordered by tick, fresh then warm, then emitter number, as little-endian
# float triples. The paired PC run below checks the animation routines.
SPAWN_SHA256 = "35a8c3c8ddd2ff1fdbe2801c4248785254447ff1eb04ffb7458d9fc00d3bc600"


def team_saves(original, native):
    base = "/units/cybran/ucb0021/ucb0021_"
    model, deploy, door = [base + suffix for suffix in ("lod0.scm", "adeploy01.sca", "adoor01.sca")]
    with zipfile.ZipFile(GAME / "gamedata" / "units.scd") as archive:
        entries = {"/" + item.filename.replace("\\", "/").lower(): item for item in archive.infolist()}

        def read(name):
            stem, extension = name.rsplit(".", 1)
            entry = entries.get(name) or entries[stem + ".win." + extension]
            if not 36 <= entry.file_size <= 32 << 20:
                raise ValueError(f"Unexpected size for {name}")
            with open_member(archive, entry) as stream:
                data = stream.read()
            if len(data) != entry.file_size:
                raise ValueError(f"Incomplete {name}")
            return data

        geometry, start, end = map(read, (model, deploy, door))
    checked_mesh(geometry)
    if any(checked_case(data)[1] is not None for data in (start, end)):
        raise ValueError("Stale key offsets in scaffold animation")
    packet = record(deploy, start, model, geometry, True) + struct.pack("<I", len(end)) + end
    stride = 8 + 13 * 56  # two IDs, then local and world transforms for each bone

    def run(exe):
        cmd = [exe, "--team-saves", GAME / "bin" / "SupremeCommander2.exe"]
        output = subprocess.run(cmd, cwd=exe.parent, input=packet, stdout=subprocess.PIPE,
                                timeout=120, check=True).stdout
        if len(output) != 30 * stride:
            raise ValueError(f"Incomplete scaffold samples from {exe.name}")
        return output

    pc, port = run(original), run(native)

    # The spawn position is one unit above the final emitter world position.
    def origins(frame):
        for slot in range(2, 13, 2):
            x, y, z = struct.unpack_from("<3f", port, frame + 8 + 56 * slot + 44)
            yield struct.pack("<3f", x, y + 1, z)

    points = bytearray()
    counts = []
    for site, first in enumerate((4223, 5910, 5917)):
        for phase in range(5):
            offset = (site * 5 + phase) * 2 * stride
            if pc[offset:offset+2*stride] != port[offset:offset+2*stride]:
                raise ValueError(f"Scaffold pose mismatch at tick {first+phase}")
            early, restored = struct.unpack_from("<II", port, offset)
            saved, late = struct.unpack_from("<II", port, offset + stride)
            if not (early < restored == saved < late and late - early == 5443):
                raise ValueError(f"Unexpected control order at tick {first+phase}")

        fresh, warm = list(origins(offset)), list(origins(offset + stride))
        points += b"".join(fresh + warm)
        counts.append(sum(a != b for a, b in zip(fresh, warm)))
    if counts != [3, 4, 4] or hashlib.sha256(points).hexdigest() != SPAWN_SHA256:
        raise ValueError(f"Unexpected drone origins for the two control orders ({counts})")
    print("PC and x64 matched 390 local and world bone samples and reproduced 36 drone origins.")
    print("Fresh and warm histories differed at 3, 4 and 4 emitters at ticks 4228, 5915 and 5922.")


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
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--team-saves", action="store_true",
                        help="compare restored Cybran scaffold poses and emitter origins")
    if parser.parse_args().team_saves:
        team_saves(BUILD / "orig32_poseblend.exe", BUILD / "port64_poseblend.exe")
    else:
        main()
