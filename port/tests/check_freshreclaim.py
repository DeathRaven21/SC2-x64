"""Exercise the supplied Unit and Prop methods in a local reclaim order."""
from collections import Counter

from check_wreckage import compare, members, value


def script():
    yield from members()
    yield from members((("Unit", ("OnStartReclaim", "OnStopReclaim", "OnReclaimed")),))
    yield b"prop={"
    yield from members((("Prop", ("OnReclaimed",)),))
    yield b"},"


def main():
    count = 256
    trace = compare(count, "freshreclaim", script())
    lines = trace.splitlines()[-count:]
    if len(lines) != count:
        raise AssertionError("Incomplete run")
    totals = Counter()
    ticks = 0
    moved = 0
    for i, line in enumerate(lines):
        raw, events = line.split(b" [setup:", 1)
        words = raw.split()
        if len(words) < 14 or len(words) % 13 != 1 or words[-1] != b"0":
            raise AssertionError((i, "Unexpected transcript or prop leak"))
        beats = len(words) // 13
        ticks += beats
        last = words[-14:-1]
        if int(last[0], 16) != beats or last[5] != b"0":
            raise AssertionError((i, "Command did not finish", last))
        j = 2 * i
        rejected = i % 13 == 6
        wreck = not rejected and j % 11 != 4
        if (last[10] != (b"0" if rejected else b"7") or
                (b"[UStartReclaim" in events) == rejected or
                (b"uVOnReclaimed" in events) == rejected or
                (b"[PStartReclaim" in events) != wreck or
                (b"rpd" in events) != wreck):
            raise AssertionError((i, events[-260:]))
        if i % 3 == 1 and not rejected:
            start = 64 + j % 7 * 4 + 20 + i % 8
            if value(last[11]) >= start:
                raise AssertionError((i, "No approach movement"))
            moved += 1
        # Accumulating the fractional per-tick yield rounds at float precision.
        # The two executables must still agree on every bit at every tick.
        fraction = min(1, .125 * (1 + j % 11)) if wreck else 0
        expected_energy = 500 + fraction * (13.125 + j % 31) * .25 * ((j + 1) % 7)
        expected_mass = 300 + fraction * (7.25 + j % 51) * .125 * (j % 9)
        energy, mass = map(value, last[6:8])
        if not (abs(energy - expected_energy) < .001 and abs(mass - expected_mass) < .001):
            raise AssertionError((i, energy, expected_energy, mass, expected_mass))
        totals["rejected" if rejected else ("collected" if wreck else "absent")] += 1
    print(f"Matched {count} orders, {ticks:,} ticks, {len(trace):,} bytes, "
          f"{moved} approaches, {dict(totals)}")


if __name__ == "__main__":
    main()
