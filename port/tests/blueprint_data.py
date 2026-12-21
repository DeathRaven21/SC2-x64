"""Read literal blueprint tables from the supplied bp.scd without running Lua.

Usage from engine/port:
    python tests/blueprint_data.py
    python tests/blueprint_data.py --write ability_input --kind AbilityBlueprint --limit 1

Only straight-line table constructors are accepted. A GETGLOBAL immediately
before a literal is a name, never a lookup. A CALL terminates a literal, never
invokes a function. The four nested Sound literals use the same inert Bank/Cue
name construction as SoundLua.cpp. No sound is played or loaded.
"""
import argparse
import collections
from contextlib import ExitStack
from dataclasses import dataclass
import math
from pathlib import Path
import re
import struct
import subprocess
import zipfile

from check_dds_archives import BUILD, GAME, open_member


HEADER = b"\x1bLuaQ\x00\x01\x04\x04\x04\x04\x00"
MAX_BYTES = 16 << 20
MAX_DEPTH = 16
MAX_ENTRIES = 200000


@dataclass
class NestedConstructor:
    name: str
    fields: dict


class NotLiteral(ValueError):
    pass


class Cursor:
    def __init__(self, data):
        if len(data) > MAX_BYTES:
            raise NotLiteral("oversize blueprint")
        self.data = data
        self.at = 0

    def take(self, n):
        end = self.at + n
        if n < 0 or end > len(self.data):
            raise NotLiteral("truncated blueprint")
        block = self.data[self.at:end]
        self.at = end
        return block

    def uint(self):
        return int.from_bytes(self.take(4), "little")

    def string(self):
        n = self.uint()
        if not n:
            return ""
        raw = self.take(n)
        if raw[-1]:
            raise NotLiteral("unterminated string")
        return raw[:-1].decode("utf-8", "surrogateescape")

    def constant(self):
        tag = self.take(1)[0]
        if tag == 0:
            return None
        if tag == 1:
            return bool(self.take(1)[0])
        if tag == 3:
            value = struct.unpack("<f", self.take(4))[0]
            if not math.isfinite(value):
                raise NotLiteral("non-finite number")
            return value
        if tag == 4:
            return self.string()
        raise NotLiteral("unexpected constant tag")


def read_chunk(data):
    buf = Cursor(data)
    if buf.take(12) != HEADER:
        raise NotLiteral("not a 32-bit SC2 Lua 5.1 chunk")
    buf.string()  # source name
    buf.take(8)   # first and last lines
    upvalues, params, _, stack = buf.take(4)
    if upvalues > 1 or params or not stack:
        raise NotLiteral("non-top-level function")
    n = buf.uint()
    if n > MAX_ENTRIES:
        raise NotLiteral("too many instructions")
    code = buf.take(4 * n)
    n = buf.uint()
    if n > MAX_ENTRIES:
        raise NotLiteral("too many constants")
    constants = [buf.constant() for _ in range(n)]
    if buf.uint():
        raise NotLiteral("nested functions")
    buf.take(4 * buf.uint())  # line information
    if buf.uint() or buf.uint() or buf.at != len(data):
        raise NotLiteral("unexpected locals, upvalues or trailing bytes")
    return [word for word, in struct.iter_unpack("<I", code)], constants, stack


def decode(data, *, global_name=None, global_names=None):
    """Return (constructor, fields) pairs. Tables keep their one-based numeric keys."""
    if global_names is not None:
        if global_name is not None or not global_names or len(set(global_names)) != len(global_names):
            raise NotLiteral("expected an ordered list of unique global names")
        globals_expected = tuple(global_names)
    elif global_name is not None:
        globals_expected = (global_name,)
    else:
        globals_expected = ()
    code, constants, stack = read_chunk(data)
    names, registers, results = {}, {}, []

    def constant(index):
        if index >= len(constants):
            raise NotLiteral("invalid constant index")
        return constants[index]

    def scalar(arg):
        if arg & 256:
            return constant(arg & 255)
        if arg not in registers:
            raise NotLiteral("missing table value")
        return registers.pop(arg)

    def table(register):
        target = registers.get(register)
        if not isinstance(target, dict):
            raise NotLiteral("invalid table reference")
        return target

    def assign(target, key, value):
        if type(key) not in (str, int, float):
            raise NotLiteral("unsupported key type")
        if value is None:
            target.pop(key, None)
        else:
            target[key] = value

    if not code or code[-1] & 63 != 30:
        raise NotLiteral("missing return")
    for pos, word in enumerate(code):
        op, a = word & 63, (word >> 6) & 255
        b, c, bx = word >> 23, (word >> 14) & 511, word >> 14
        if a >= stack:
            raise NotLiteral("register out of range")
        if op == 5:  # GETGLOBAL names the outer constructor or a nested Sound
            kind = constant(bx)
            if not isinstance(kind, str) or not re.fullmatch(r"[A-Za-z0-9_]+", kind):
                raise NotLiteral("unexpected constructor name")
            names[a] = kind
        elif op == 1:  # LOADK
            registers[a] = constant(bx)
        elif op == 2 and b <= 1 and c == 0:  # LOADBOOL, no skip
            registers[a] = bool(b)
        elif op == 10:  # NEWTABLE
            registers[a] = {}
        elif op == 9:  # SETTABLE
            target = table(a)
            key, value = scalar(b), scalar(c)
            if target is value:
                raise NotLiteral("self-reference")
            assign(target, key, value)
        elif op == 34 and b and c:  # SETLIST, 50 entries per block
            target = table(a)
            for i in range(1, b + 1):
                if a + i >= stack:
                    raise NotLiteral("list register out of range")
                assign(target, (c - 1) * 50 + i, scalar(a + i))
        elif op == 7 and globals_expected:  # SETGLOBAL on a literal table
            slot = len(results)
            if (a or names or slot >= len(globals_expected) or constant(bx) != globals_expected[slot]
                    or (slot + 1 == len(globals_expected)) != (pos == len(code) - 2)):
                raise NotLiteral("unexpected global assignment")
            results.append((globals_expected[slot], table(a)))
            del registers[a]
        elif op == 28 and b == 2 and a in names and not globals_expected:  # CALL with one literal
            kind = names.pop(a)
            fields = table(a + 1)
            del registers[a + 1]
            if c == 1 and a == 0 and kind.endswith("Blueprint"):
                results.append((kind, fields))
            elif c == 2 and a > 0 and kind == "Sound":
                registers[a] = NestedConstructor(kind, fields)
            else:
                raise NotLiteral("unsupported constructor form")
        elif op == 30 and b == 1 and pos == len(code) - 1:
            if names or registers:
                raise NotLiteral("incomplete constructor")
        else:
            raise NotLiteral(f"unsupported opcode {op} at word {pos}")
    if globals_expected and len(results) != len(globals_expected):
        raise NotLiteral("missing global table")
    return results


def blueprints(path=None):
    """Yield (member name, constructor name, fields) in archive order."""
    path = Path(path or GAME / "gamedata" / "bp.scd")
    with zipfile.ZipFile(path) as archive:
        for item in archive.infolist():
            if not item.filename.lower().endswith(".bp"):
                continue
            if item.file_size > MAX_BYTES:
                raise NotLiteral(f"oversize record {item.filename}")
            with open_member(archive, item) as f:
                data = f.read(MAX_BYTES + 1)
            try:
                for kind, fields in decode(data):
                    yield item.filename, kind, fields
            except NotLiteral as error:
                raise NotLiteral(f"{item.filename}: {error}") from error


def pack_record(path, kind, fields, canonical=False):
    """Serialize only inert data for tests/blueprint_data.h."""
    payload = bytearray()

    def text(s):
        b = s.encode("utf-8", "surrogateescape")
        payload.extend(struct.pack("<I", len(b)))
        payload.extend(b)

    def key_order(key):
        if type(key) is str:
            b = key.encode("utf-8", "surrogateescape")
            return b"\x01" + struct.pack("<I", len(b)) + b
        return b"\x02" + struct.pack("<f", key)

    def value(v, depth):
        if depth > MAX_DEPTH or len(payload) > MAX_BYTES:
            raise NotLiteral("table nesting or size exceeds fixture limit")
        if type(v) is str:
            payload.append(1)
            text(v)
        elif type(v) in (int, float):
            payload.append(2)
            payload.extend(struct.pack("<f", v))
        elif type(v) is bool:
            payload.append(3 if v else 4)
        elif type(v) is dict:
            if len(v) > MAX_ENTRIES:
                raise NotLiteral("oversize table")
            payload.append(5)
            payload.extend(struct.pack("<I", len(v)))
            for key in (sorted(v, key=key_order) if canonical else v):
                value(key, depth + 1)
                value(v[key], depth + 1)
        elif type(v) is NestedConstructor and v.name == "Sound":
            bank = v.fields.get("Bank")
            cue = v.fields.get("Cue")
            if type(bank) is not str or type(cue) is not str:
                raise NotLiteral("unsupported Sound constructor")
            # SoundLua.cpp, 0x512a10. LodCutoff is ignored by this helper.
            value("SC2/" + bank.split("\0", 1)[0] + "/" + cue.split("\0", 1)[0], depth)
        else:
            raise NotLiteral("unsupported value in table")
    text(path)
    text(kind)
    value(fields, 0)
    if len(payload) > MAX_BYTES:
        raise NotLiteral("fixture record too large")
    return struct.pack("<I", len(payload)) + payload


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", help="write a named fixture inside port/build")
    parser.add_argument("--kind", action="append", help="restrict records by constructor")
    parser.add_argument("--limit", type=int, help="maximum per kind")
    parser.add_argument("--verify", action="store_true", help="compare records through both test VMs")
    args = parser.parse_args()
    if args.write and not re.fullmatch(r"[A-Za-z0-9_]+", args.write):
        parser.error("use a bare fixture name")
    if args.limit is not None and args.limit < 1:
        parser.error("limit must be positive")
    counts = collections.Counter()
    skipped = 0
    with ExitStack() as resources:
        stream = None
        if args.write:
            stream = resources.enter_context((BUILD / (args.write + ".bpdat")).open("wb"))
        runners = []
        checked_bytes = 0
        if args.verify:
            for target in ("orig32_bpdata.exe", "port64_bpdata.exe"):
                runner = subprocess.Popen([BUILD / target, "--input"], cwd=BUILD,
                                          stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                          creationflags=subprocess.CREATE_NO_WINDOW)
                runners.append(resources.enter_context(runner))
        for path, kind, fields in blueprints():
            if args.kind and kind not in args.kind:
                continue
            if args.limit and counts[kind] >= args.limit:
                continue
            try:
                record = pack_record(path, kind, fields)
            except NotLiteral as exc:
                skipped += 1
                print(f"Skipped {path}: {exc}")
                continue
            if stream:
                stream.write(record)
            if runners:
                expected = pack_record(path, kind, fields, canonical=True)
                for runner in runners:
                    runner.stdin.write(record)
                    runner.stdin.flush()
                    header = runner.stdout.read(4)
                    if header != expected[:4] or runner.stdout.read(len(expected) - 4) != expected[4:]:
                        raise ValueError(f"{runner.args[0]}: fixture mismatch for {path}")
                checked_bytes += len(expected)
            counts[kind] += 1
        for runner in runners:
            runner.stdin.close()
            if runner.stdout.read(1) or runner.wait():
                raise RuntimeError(f"abnormal end of {runner.args[0]}")
        if runners:
            print(f"Both Lua tables matched {checked_bytes:,} canonical bytes")
    for name, n in sorted(counts.items()):
        print(f"{name} {n}")
    print(f"{sum(counts.values())} literal tables, {skipped} skipped")
    return 0 if counts else 1


if __name__ == "__main__":
    raise SystemExit(main())
