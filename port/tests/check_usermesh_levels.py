"""Compare CPU mesh sections and animated skin palettes for supplied UEF assets."""
import struct
import subprocess
import zipfile

from blueprint_data import blueprints
from check_dds_archives import BUILD, GAME, open_member
from check_scm import checked_mesh
from check_sca import checked_case


def displays():
    units = ("uul0001", "uul0002", "uub0702")
    paths = {f"units/uef/{unit}/{unit}_unit.bp": unit for unit in units}
    result = {}
    for path, kind, fields in blueprints():
        unit = paths.get(path.lower().replace("\\", "/"))
        if unit and kind == "UnitBlueprint":
            result[unit] = fields["Display"]
            if len(result) == len(units):
                return result
    raise ValueError("missing UEF unit blueprints")


def levels(archive, entries, unit, display):
    data = bytearray()
    sections = []
    mesh = display["Mesh"]
    lods = mesh["LODs"]
    counts = set()
    cutoffs = []
    if set(lods) != {1, 2, 3}:
        raise ValueError(f"expected three detail levels for {unit}")
    for level in range(3):
        key = f"units/uef/{unit}/{unit}_lod{level}.win.scm"
        entry = entries[key]
        if not 64 <= entry.file_size <= 4 << 20:
            raise ValueError(f"unexpected geometry size for {key}")
        with open_member(archive, entry) as stream:
            raw = stream.read()
        if len(raw) != entry.file_size or raw[:8] != b"MODL\x07\x00\x00\x00":
            raise ValueError(f"expected SCM version 7 for {key}")
        _, bones, _, _ = checked_mesh(raw)
        if bones >= 128:
            raise ValueError(f"{key} exceeds the test palette size")
        offset, count = struct.unpack_from("<II", raw, 48)
        lod = lods[level + 1]
        cutoffs.append(lod["LODCutoff"])
        sets = lod["MaterialSets"]
        if not sets or any(len(s["Materials"]) != count for s in sets.values()):
            raise ValueError(f"materials do not match geometry for {key}")
        counts.add((len(sets), count))
        words = struct.unpack_from(f"<{5 * count}I", raw, offset)
        sections.append([f"{w:08x}".encode() for w in words])
        data.extend(struct.pack("<I", len(raw)))
        data.extend(raw)
    if len(counts) != 1:
        raise ValueError(f"unexpected material layout change for {unit}")
    data.extend(struct.pack("<4f3I", display["UniformScale"], *cutoffs,
                            mesh.get("LODReduceImmune", False), *counts.pop()))
    clips = [key for key in sorted(entries)
             if key.startswith(f"units/uef/{unit}/{unit}_") and key.endswith(".win.sca")]
    if not 1 <= len(clips) <= 32:
        raise ValueError(f"unexpected number of animations for {unit}")
    data.extend(struct.pack("<I", len(clips)))
    for key in clips:
        entry = entries[key]
        if not 36 <= entry.file_size <= 1 << 20:
            raise ValueError(f"unexpected animation size for {key}")
        with open_member(archive, entry) as stream:
            clip = stream.read()
        version, diagnostic = checked_case(clip)
        if len(clip) != entry.file_size or version != 101 or diagnostic is not None:
            raise ValueError(f"expected original, directly sampleable SCA for {key}")
        data.extend(struct.pack("<I", len(clip)))
        data.extend(clip)
    return data, sections, clips


def run(exe, data, count):
    result = subprocess.run([BUILD / exe, "--clips"], input=data, stdout=subprocess.PIPE,
                            cwd=BUILD, timeout=60, check=True)
    lines = result.stdout.splitlines()
    if len(lines) != count:
        raise ValueError(f"{exe} returned {len(lines)} samples")
    for i, line in enumerate(lines):
        if not line.startswith(f"{i:04d} {i % 3} ".encode()):
            raise ValueError(f"{exe} unexpected LOD at sample {i}")
    return lines


def main():
    with zipfile.ZipFile(GAME / "gamedata" / "units.scd") as archive:
        entries = {item.filename.lower().replace("\\", "/"): item for item in archive.infolist()}
        for unit, display in displays().items():
            payload, sections, clips = levels(archive, entries, unit, display)
            count = 48 + 24 * len(clips)
            original = run("orig32_usermesh.exe", payload, count)
            native = run("port64_usermesh.exe", payload, count)
            for i, (a, b) in enumerate(zip(original, native)):
                if a != b:
                    raise ValueError(f"{unit} sample {i} differs at LOD {i % 3}")
                words = b.split()
                materials = sections[i % 3]
                end = 9 + len(materials)
                if words[9:end] != materials or len(words) <= end or (len(words) - end) % 12:
                    raise ValueError(f"{unit} sample {i} has incomplete geometry or skin data")
                if i >= 48 and any((int(w, 16) & 0x7f800000) == 0x7f800000 for w in words[end:]):
                    raise ValueError(f"{unit} sample {i} has a nonfinite skin matrix")
            for n, clip in enumerate(clips):
                for lod in range(3):
                    start = 48 + 24 * n + lod
                    first = 9 + len(sections[lod])
                    poses = {tuple(line.split()[first:]) for line in native[start:start+24:3]}
                    if len(poses) < 2:
                        raise ValueError(f"{clip} produced no motion at LOD {lod}")
            print(f"{unit} matched {count} samples across 3 LODs and {len(clips)} clips")


if __name__ == "__main__":
    main()
