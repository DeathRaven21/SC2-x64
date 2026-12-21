"""Exercise all four neural attack plans with supplied literal weight arrays.

Read the base and DLC1 Lua tables as inert data. The comparison harness uses
an isolated import callback returning those tables and never runs game scripts.
"""
import io
import re
import struct
import subprocess
import zipfile

from blueprint_data import BUILD, GAME, MAX_BYTES, NotLiteral, decode, open_member, pack_record


NETWORKS = ("AirAttack", "BomberAttack", "LandAttack", "NavalAttack")
LAYERS = ("InputWeights", "InputBiasWeights", "HiddenWeights", "HiddenBiasWeights")
DIMS = ("NumInputNodes", "NumHiddenNodes", "NumOutputNodes")
BASE = "lua/AI/skirmish/NeuralNetData.lua"
DLC = "mods/DLC1/shadow/lua/ai/skirmish/NeuralNetData.lua"


def read(path, name):
    if path.is_dir():
        with (path / name).open("rb") as src:
            return src.read(MAX_BYTES + 1)
    with zipfile.ZipFile(path) as z, open_member(z, z.getinfo(name)) as src:
        return src.read(MAX_BYTES + 1)


def layers(name, table):
    dimensions = (34, 92, 12) if name in NETWORKS[:2] else (34, 98, 15)
    if tuple(table) != DIMS + LAYERS or tuple(table[k] for k in DIMS) != dimensions:
        raise ValueError(f"unexpected network shape for {name}")
    n, hidden, output = dimensions
    for key, count in zip(LAYERS, (n * hidden, hidden, hidden * output, output)):
        row = table[key]
        if list(row) != list(range(1, count + 1)):
            raise ValueError(f"malformed {name} {key}")
        yield key, struct.pack(f"<{count}f", *row.values())


def verify_text(data, tables):
    """Check all decimal literals against the compiled 32-bit values in order."""
    if len(data) > MAX_BYTES:
        raise ValueError("oversize network source")
    lines = iter(line.strip() for line in io.StringIO(data.decode("ascii")) if line.strip())

    def expect(value):
        if next(lines, None) != value:
            raise ValueError(f"expected {value!r} in neural weight source")

    for name, table in tables.items():
        expect(name + " = {")
        for key in DIMS:
            expect(f"{key} = {int(table[key])},")
        for key, raw in layers(name, table):
            expect(key + " = {")
            for i in range(0, len(raw), 4):
                text = next(lines, "")
                if not re.fullmatch(r"-?[0-9]+\.[0-9]+,", text):
                    raise ValueError(f"non-numeric entry in {name} {key}")
                if struct.pack("<f", float(text[:-1])) != raw[i:i + 4]:
                    raise ValueError(f"compiled and text weights differ in {name} {key}[{i//4+1}]")
            expect("},")
        expect("}")
    if next(lines, None) is not None:
        raise ValueError("unexpected trailing neural data")


def read_networks():
    directory = GAME / "gamedata"
    sources = [("lua.scd", BASE), ("z_lua_dlc1.scd", DLC)]
    previous = None
    for filename, member in sources:
        binary = read(directory / filename, member)
        tables = dict(decode(binary, global_names=NETWORKS))
        if previous is not None and previous != tables:
            raise ValueError("base and DLC1 use different neural networks")
        previous = tables
        verify_text(read(directory / filename.replace("lua", "uncompiled_lua"),
                         "uncompiled/" + member), tables)
    # A multi-table chunk cannot be accepted by the single-name reader.
    for args in ({"global_name": NETWORKS[0]}, {"global_names": NETWORKS[::-1]},
                 {"global_names": NETWORKS[:-1]}, {"global_names": NETWORKS + ("Extra",)}):
        try:
            decode(binary, **args)
        except NotLiteral:
            continue
        raise ValueError(f"accepted the wrong global list {args}")
    return tables


def compare(test, records):
    def run(arch):
        exe = BUILD / f"{arch}_{test}.exe"
        return subprocess.run([exe, "--input"], cwd=BUILD, input=records,
                              stdout=subprocess.PIPE, check=True, timeout=60).stdout
    original = run("orig32")
    if run("port64") != original:
        raise ValueError(f"{test} decision trace differs")
    return original


def main():
    data = read_networks()
    order = (NETWORKS[0], NETWORKS[2], NETWORKS[1], NETWORKS[3])
    payload = b"".join(pack_record(BASE, key, {key: data[key]}) for key in order)
    count = 128
    trace = compare("airthink", payload * (count // len(order)))
    reads = 0
    # Debug announcements can occupy several lines within a single case.
    cases = trace.split(b"case ")[1:]
    if len(cases) != count:
        raise ValueError("missing attack scenarios")
    for index, key in enumerate(order):
        imports = []
        for case in cases[index::len(order)]:
            match = re.search(rb"events=(\d+)/", case)
            if case.split(None, 2)[1] != key.encode("ascii") or not match:
                raise ValueError(f"missing {key} trace")
            imports.append(int(match[1]))
        if len(imports) != count // len(order) or sum(imports) < len(imports) // 2:
            raise ValueError(f"too few neural evaluation traces for {key}")
        reads += sum(imports)
    total = sum(len(blob) // 4 for name, table in data.items() for _, blob in layers(name, table))
    print(f"{len(data)} networks, {total:,} weights and biases, {count} attack scenarios, "
          f"{reads} imports matched")


if __name__ == "__main__":
    main()
