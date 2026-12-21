"""Check capture completion with the supplied Unit.lua. Build capturetransfer first."""
from collections import Counter
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

PORT = Path(__file__).resolve().parents[1]
BUILD = PORT / "build"
GAME = PORT.parents[1] / "SC2 Game Copy"


def methods():
    with ZipFile(GAME / "gamedata" / "uncompiled_lua.old") as archive:
        source = archive.read("uncompiled/lua/sim/Unit.lua").replace(b"\r", b"")
    for name in (b"IsDead", b"OnCaptured"):
        # Leave the bodies unchanged. The fixture supplies their class table.
        match = re.search(rb"(?ms)^([ \t]+)" + name +
                          rb"\s*=\s*function\b.*?^\1end,", source)
        if not match:
            raise ValueError(f"Could not isolate {name!r} from Unit.lua")
        yield match[0]


def compare(count):
    def run(arch):
        return subprocess.check_output(
            [BUILD / f"{arch}_capturetransfer.exe", str(count),
             GAME / "bin" / "SupremeCommander2.exe", path], cwd=BUILD, timeout=120)

    with TemporaryDirectory(dir=BUILD) as directory:
        path = Path(directory) / "members.lua"
        path.write_bytes(b"\n".join(methods()))
        original, port = run("orig32"), run("port64")
    if port != original:
        raise AssertionError("Capture callback transcripts disagree")

    lines = port.splitlines()[-count:]
    if len(lines) != count:
        raise AssertionError("Not all capture trials produced records")
    totals = Counter()
    for i, line in enumerate(lines):
        fields = line.split()
        if int(fields[0]) != i:
            raise AssertionError((i, line))
        campaign, full, unlimited = bool(i & 1), bool(i & 2), bool(i & 4)
        protected, blocked = i % 11 == 7, i % 13 == 2 or i % 17 == 8
        accepted = not (protected or blocked or (full and not unlimited and not campaign))
        trace = fields[-1]
        if not trace.startswith(b"sSTt"):
            raise AssertionError((i, trace))
        if protected:
            if trace != b"sSTtKxX":
                raise AssertionError((i, trace))
            totals["protected"] += 1
        elif accepted:
            if not trace.startswith(b"sSTtC") or not trace.endswith(b"N"):
                raise AssertionError((i, trace))
            totals["changed"] += 1
            if full and campaign and not unlimited:
                totals["campaign overrides"] += 1
        else:
            if trace not in (b"sSTtCRxX", b"sSTtCFRxX"):
                raise AssertionError((i, trace))
            totals["refused"] += 1
        # The campaign override is temporary unless the receiving brain
        # already ignored the cap. Retirement is queued only on success.
        ignore, retired, queued = map(int, fields[-9:-6])
        if (ignore, retired, queued) != (unlimited, accepted, accepted):
            raise AssertionError((i, line))
    print(f"Matched {count:,} Unit.lua captures ({len(port):,} bytes), {dict(totals)}")


if __name__ == "__main__":
    compare(1024)
