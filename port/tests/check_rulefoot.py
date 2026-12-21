"""Check supplied pathfinding definitions as data. Never run the supplied chunk."""

import subprocess
from blueprint_data import BUILD, GAME, MAX_BYTES, NotLiteral, pack_record, read_chunk


def footprint_records(chunk):
    code, constants, stack = read_chunk(chunk)
    names = {"LAND", "SEABED", "SUB", "WATER", "AIR", "IgnoreStructures"}
    values = {}
    registers = {}
    result = None

    def const(k):
        if k >= len(constants):
            raise NotLiteral("footprint constant out of range")
        return constants[k]

    def get(k):
        if k >= stack or k not in registers:
            raise NotLiteral("missing footprint literal")
        return registers.pop(k)

    for i, word in enumerate(code):
        op, a = word & 63, (word >> 6) & 255
        b, c, bx = word >> 23, (word >> 14) & 511, word >> 14
        if a >= stack:
            raise NotLiteral("footprint register out of range")
        if op == 1:
            registers[a] = const(bx)
        elif op == 7 and i < 12 and const(bx) in names:
            v = get(a)
            if type(v) is not float or not 0 <= v <= 255 or not v.is_integer():
                raise NotLiteral("invalid layer mask")
            values[const(bx)] = int(v)
        elif op == 5 and const(bx) in values:
            registers[a] = values[const(bx)]
        elif op == 5 and const(bx) in ("SpecFootprints", "bitlib"):
            registers[a] = const(bx)
        elif op == 38 and get(b) == "bitlib" and const(c) == "bor":
            registers[a] = "bitlib.bor"
        elif op == 28 and b == 3 and c == 2 and get(a) == "bitlib.bor":
            registers[a] = get(a + 1) | get(a + 2)
        elif op == 10:
            registers[a] = {}
        elif op == 9 and b >= 256 and isinstance(registers.get(a), dict):
            v = const(c - 256) if c >= 256 else get(c)
            if type(v) not in (str, float, int):
                raise NotLiteral("unexpected footprint field")
            registers[a][const(b - 256)] = v
        elif op == 34 and a == 1 and 0 < b <= 50 and c == 1:
            for index in range(1, b + 1):
                registers[a][index] = get(a + index)
        elif op == 28 and a == 0 and b == 2 and c == 1 and i == len(code) - 2 and get(a) == "SpecFootprints":
            result = get(1)
        elif op == 30 and b == 1 and i == len(code) - 1:
            if result and not registers:
                return result
        else:
            raise NotLiteral(f"unsupported footprint data at word {i}")
    raise NotLiteral("missing footprint definitions")


def main():
    name = "lua/common/footprints.lua"
    with (GAME / "gamedata" / "lua.scd" / name).open("rb") as f:
        data = footprint_records(f.read(MAX_BYTES + 1))
    payload = pack_record(name, "SpecFootprints", data)
    expected = None
    for exe in ("orig32_rulefoot.exe", "port64_rulefoot.exe"):
        actual = subprocess.run([BUILD / exe, "--input"], cwd=BUILD, input=payload, stdout=subprocess.PIPE,
                                check=True, creationflags=subprocess.CREATE_NO_WINDOW).stdout
        if expected is not None and actual != expected:
            raise ValueError("footprint output mismatch")
        for i, record in data.items():
            if f"{record['Name']}.{i - 1} ".encode() not in actual:
                raise ValueError("missing or reordered footprint")
        expected = actual
    print(f"Matched {len(data)} footprint definitions and all size/capability lookups, {len(expected)} bytes")


if __name__ == "__main__":
    main()
