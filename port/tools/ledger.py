# ledger.py: bookkeeping for the top-to-bottom port. port/LEDGER.tsv has one row per function start of the original exe
# (address, status, where it went, note); re/starts.tsv (tools/starts.py) is the list of every start.
# A start needs a row when it is in the decomp or when something refers to it (flags C, V, J, I of starts.py).
# A start with neither is dead code - an out-of-line copy of an inline function that nothing calls - and counts as
# "dead" without a row; it may still get a row when the port has its equivalent.
#   ledger.py 0xFROM 0xTO [-a] list the starts in the range that still need a row (-a: also the dead ones), each
#                              with its reference flags, size and first instructions
#   ledger.py --stats          totals by status, and how far the pass reaches
#   ledger.py --check          verify starts, status, order and complete coverage inside declared spans
import os, re, sys, subprocess, collections
from bisect import bisect_left
from workspace import STARTS, OBJDUMP, EXE

HERE = os.path.dirname(os.path.abspath(__file__))
LEDGER = os.path.join(HERE, "..", "LEDGER.tsv")
STATUS = {
    "ported": "transcribed and proven identical to the original code by a differential test",
    "inline": "small function that exists in the port as an inline or template member (exercised through its users)",
    "dup": "second copy of code that is already ported (same instructions, or a register-argument thunk to it)",
    "adapted": "tested against the original with a documented change in behavior",
    "untested": "transcribed, but no test runs it (reason in the note)",
    "glue": "type registration / serializer / reflection glue: waits for the gpg reflection code further down",
    "runtime": "compiler or C++ library support code (exception cleanup, static-object teardown, std::string...): comes from the 64-bit toolchain, nothing to port",
    "blocked": "not ported yet; the note says what it waits for",
    "unused": "in the decomp, but nothing in the exe can reach it (the note says what it is); left out of the port",
}

def starts():
    out = []
    # Split the size of the preceding entry, preserving the total byte count.
    # M means manually verified, with no known callers. The corpus stays read-only.
    with open(os.path.join(HERE, "extra_starts.tsv"), encoding="utf-8") as f:
        extra = sorted((int(s.split("\t")[0],16) for s in f if s.strip() and not s.startswith("#")), reverse=True)
    # The scan looks for preceding padding. Its first candidate misses
    # the wrapper at the very start of the supplied .text section.
    with open(STARTS) as src:
        for ln in src:
            a, flags, n = ln.rstrip("\n").split("\t")
            a = int(a,16)
            if not out and extra and 0x401000 <= extra[-1] < a:
                while extra and extra[-1] < a:
                    cut = extra.pop()
                    end = min(a, extra[-1]) if extra else a
                    if cut == end:
                        raise ValueError("duplicate extra start %x" % cut)
                    out.append((cut, "M", end-cut))
            end = a+int(n)
            while extra and extra[-1] < end:
                cut = extra.pop()
                if cut <= a:
                    raise ValueError("invalid or duplicate extra start %x" % cut)
                out.append((a, flags, cut-a))
                a, flags = cut, "M"
            out.append((a, flags, end-a))
    if extra:
        raise ValueError("extra start outside code %x" % extra[-1])
    return out

def ledger():
    rows = collections.OrderedDict()
    if os.path.exists(LEDGER):
        with open(LEDGER, encoding="utf-8") as source:
            for ln in source:
                if ln.startswith("#") or not ln.strip(): continue
                p = ln.rstrip("\n").split("\t")
                address = int(p[0], 16)
                if address in rows:
                    raise ValueError("duplicate ledger row %x" % address)
                rows[address] = p
    return rows

def spans():
    # "#span 0xLO 0xHI" lines of the ledger: the address ranges the pass has gone through completely
    out = []
    with open(LEDGER, encoding="utf-8") as source:
        for ln in source:
            if ln.startswith("#span "):
                p = ln.split(); out.append((int(p[1], 16), int(p[2], 16)))
    return out

def merged_spans(ranges):
    # New discoveries often join an older span or entirely contain it.
    # Use the union for both checking and byte totals. Keep the ledger intact.
    result = []
    for lo, hi in sorted(ranges):
        if hi <= lo:
            raise ValueError("bad span 0x%x .. 0x%x" % (lo, hi))
        if result and lo <= result[-1][1]:
            result[-1] = (result[-1][0], max(result[-1][1], hi))
        else:
            result.append((lo, hi))
    return result


def covered_starts(st, ranges):
    # starts() is sorted. Tuple prefixes keep lo inclusive and hi exclusive.
    for lo, hi in merged_spans(ranges):
        yield from st[bisect_left(st, (lo,)):bisect_left(st, (hi,))]


def needs_row(f): return any(ch in f for ch in "DCVJI")

def listing(lo, hi):
    out = subprocess.run([OBJDUMP, "-d", "--no-show-raw-insn", "--x86-asm-syntax=intel", "--start-address=0x%x" % lo,
                          "--stop-address=0x%x" % hi, EXE], capture_output=True, text=True).stdout
    ins = []
    for ln in out.splitlines():
        m = re.match(r"\s*([0-9a-f]+):\s+(.*)$", ln)
        if m: ins.append((int(m.group(1), 16), re.sub(r"\s+", " ", re.sub(r" <[^>]+>", "", m.group(2))).replace("dword ptr ", "").strip()))
    return ins

def main():
    args = sys.argv[1:]
    st = starts(); led = ledger()
    if args and args[0] == "--check":
        known = set(a for a, _, _ in st); bad = 0; last = 0
        for a, p in led.items():
            if a not in known: print("not a known start: %x" % a); bad += 1
            if a <= last: print("out of order: %x" % a); bad += 1
            if p[1] not in STATUS: print("unknown status %s at %x" % (p[1], a)); bad += 1
            last = a
        for a, flags, _ in covered_starts(st, spans()):
            if needs_row(flags) and a not in led:
                print("missing required row in completed span: %x" % a)
                bad += 1
        print("ledger rows %d, problems %d" % (len(led), bad))
        if bad: raise SystemExit(1)
        return
    if args and args[0] == "--stats":
        if not led: print("empty ledger"); return
        sp = spans()
        size = {a: n for a, f, n in st}; flag = {a: f for a, f, n in st}
        inrange = list(covered_starts(st, sp))
        missing = [a for a, f, n in inrange if a not in led and needs_row(f)]
        dead = [a for a, f, n in inrange if a not in led and not needs_row(f)]
        covered = sum(hi - lo for lo, hi in merged_spans(sp))
        for lo, hi in sp: print("span 0x%x .. 0x%x" % (lo, hi))
        print("pass covers %d starts, %d bytes; %d starts without a row%s" % (len(inrange), covered, len(missing), "".join(" %x" % a for a in missing[:8])))
        by = collections.Counter(); byb = collections.Counter(); nd = collections.Counter()
        for a, p in led.items():
            by[p[1]] += 1; byb[p[1]] += size.get(a, 0)
            if "D" not in flag.get(a, ""): nd[p[1]] += 1
        for s in STATUS:
            if by[s]: print("  %-9s %4d functions %7d bytes  (%d of them not in the decomp)  - %s" % (s, by[s], byb[s], nd[s], STATUS[s]))
        print("  %-9s %4d functions %7d bytes  - no row: referenced by nothing in the exe (unused out-of-line copies of inline functions)" % ("dead", len(dead), sum(size[a] for a in dead)))
        total = sum(n for a, f, n in st)
        print("whole exe: %d starts, %d bytes of code; pass so far = %.3f%% of the bytes" % (len(st), total, 100.0 * covered / total))
        return
    lo, hi = int(args[0], 16), int(args[1], 16)
    todo = [(a, f, n) for a, f, n in st if lo <= a < hi and a not in led and ("-a" in args or needs_row(f))]
    if not todo: print("no unlisted starts in range"); return
    ins = listing(todo[0][0], min(hi, todo[-1][0] + todo[-1][2]))
    k = 0
    for a, f, n in todo:
        while k < len(ins) and ins[k][0] < a: k += 1
        body = []; j = k
        while j < len(ins) and ins[j][0] < a + n and len(body) < 7:
            if ins[j][1] != "int3": body.append(ins[j][1])
            j += 1
        print("%x %-5s %4d | %s" % (a, f, n, "; ".join(body)[:150]))

if __name__ == "__main__":
    main()
