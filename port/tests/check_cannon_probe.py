"""Compare I04 commander loss, the northern cannon and ten tank deliveries."""
import math
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import probe_report

PC_START = "SC2OP START /maps/SC2_CA_I04/SC2_CA_I04.scmap 73531 4 2 true illuminate true"
NATIVE_START = "new SC2_CA_I04 tick 0 armies 4 difficulty 2 skip 1"
MOVIES = (14, 21, 29, 36, 44, 52, 214, 221, 228, 370, 398, 452, 460, 524, 531, 539,
          546, 558, 635, 642, 670, 677, 869, 959, 1004)


def observations(text, pc=False):
    rows = [s.removeprefix("info: ") for s in text.splitlines()]
    prefix = ("SC2OP START ", "SC2GUN ") if pc else ("new ", "SC2GUN ", "stockmissions ")
    markers = [s for s in rows if s.startswith(prefix)]
    start, end = (PC_START, "SC2GUN EXIT") if pc else (NATIVE_START, "stockmissions cannon passed")
    require(markers[:1] == [start] and markers[-1:] == [end], "Incomplete I04 run")
    require(not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", text),
            "Unexpected callback failure")
    events = [s.removeprefix("SC2GUN ") for s in markers[1:-1]]
    require(len(events) == 82, "Missing or extra I04 records")
    movies = [s for s in events if s.startswith("MOVIE ")]
    require(movies == [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(MOVIES, 1)],
            "Unexpected dialogue")
    other = [s for s in events if not s.startswith(("MOVIE ", "LOAD ", "LAYER "))]
    require(other == [
        "GOAL 15 Objective0 (0/2)", "CANNON 360 2097194 true",
        "BEFORE 360 2097152 3145728 false", "HIT 360 85 false", "DEATH 362 false",
        "GOAL 362 Objective0 (1/2)", "START 452 2097194 ARMY_ENEM01 10 uul0101",
        "END 734 10 10 false", "GOAL 876 Objective1 (0/3)"], "Commander or volley mismatch")

    tanks, history = {}, {}
    last = -1
    for s in events:
        f = s.split()
        tick = int(f[1])
        require(tick >= last, "Event out of order")
        last = tick
        if f[0] == "LOAD":
            require(len(f) == 6 and f[4:] == ["uul0101", "CANNON_AMMO_PATROL_CHAIN_FROM_AIR"],
                    "Wrong ammo or patrol chain")
            slot, entity = int(f[2]), int(f[3])
            require(slot == len(tanks)+1 <= 10 and tick == 442+10*slot, "Wrong loading sequence")
            require(entity > 0 and entity not in tanks.values(), "Duplicate tank")
            tanks[slot] = entity
            history[slot] = []
        elif f[0] == "LAYER":
            require(len(f) == 9, "Malformed movement")
            slot, entity = int(f[2]), int(f[3])
            require(tanks.get(slot) == entity, "Unloaded tank")
            x, y, z = map(float, f[6:])
            require(all(map(math.isfinite, (x, y, z))), "Invalid position")
            # The next shell can switch layers at the launcher while the
            # current one fires. That transition is never a delivery.
            if 250 < z < 260:
                require(510 <= x <= 520 and 175 < y < 185 and 468 <= tick <= 556, "Unexpected muzzle")
                location = "muzzle"
            else:
                require(475 < x < 525 and 170 < y < 185 and 580 < z < 690 and 644 <= tick <= 733,
                        "Unexpected landing")
                location = "target"
            history[slot].append((f[4], f[5], location))
    require(len(tanks) == 10, "Missing tanks")
    for slot, steps in history.items():
        cycle = [("Land", "Air", "muzzle"), ("Air", "Land", "muzzle")]
        flight = [("Land", "Air", "muzzle"), ("Air", "Land", "target")]
        require(steps == (flight if slot == 1 else cycle + flight), f"Incomplete flight {slot}")
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    left, right = observations(pc, True), observations(native)
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match", operation="SC2_CA_I04",
                checks=checks, pc=left, x64=right)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
