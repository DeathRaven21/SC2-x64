"""Compare raw animation records read from supplied bp.scd literal tables."""
import subprocess
from collections import Counter

from blueprint_data import BUILD, blueprints, pack_record


def raw_records():
    # The supplied Blueprints.lua converts each named animation to a
    # separate record and nests its event args. For this archive all events
    # are start/end, use just these fields and have at most two entries.
    for source, kind, objects in blueprints():
        if kind != "RawAnimBlueprint":
            continue
        for key, data in objects.items():
            data["BlueprintId"] = key
            data["Source"] = source
            events = data.get("Events", {})
            if events:
                if len(events) > 2 or any(e["Trigger"] not in ("OnStart", "OnEnd") for e in events.values()):
                    raise ValueError(f"Unexpected event order in {source} {key}")
                for event in events.values():
                    if set(event) - {"Trigger", "Type", "AnimCommand", "CallbackFunc", "LuaStrArg",
                                     "AnimStateName", "AnimStartFrame", "Direction"}:
                        raise ValueError(f"Unexpected event args in {source} {key}")
                    args = {
                        "StringArg1": event.get("CallbackFunc") or event.get("AnimCommand"),
                        "StringArg2": event.get("LuaStrArg") or event.get("AnimStateName"),
                        "IntArg1": event.get("AnimStartFrame"),
                    }
                    event["Args"] = {k: v for k, v in args.items() if v is not None}
                # On equal non-frame groups the supplied comparator returns
                # true, so a two-entry Lua sort exchanges the two records.
                if len(events) == 2 and (events[2]["Trigger"] == "OnStart" or events[1]["Trigger"] == "OnEnd"):
                    events[1], events[2] = events[2], events[1]
                data["Events"] = {"Events": events}
            yield source, key, kind, data


def compare(test, records):
    sources = Counter()
    payload = bytearray()
    for source, key, kind, data in records:
        sources[source] += 1
        payload += pack_record(key, kind, data)
    if not sources:
        raise ValueError("No animation records")
    def run(arch):
        return subprocess.run([str(BUILD / f"{arch}_{test}.exe"), "--input"],
                              cwd=BUILD, input=payload, stdout=subprocess.PIPE, check=True).stdout
    orig = run("orig32")
    port = run("port64")
    if port != orig:
        for index, (a, b) in enumerate(zip(port, orig)):
            if a != b:
                raise ValueError(f"{test} offset {index}: {port[index:index+128]!r} != {orig[index:index+128]!r}")
        raise ValueError(f"{test} transcript length")
    for source, count in sources.items():
        if orig.count(source.encode()) < count:
            raise ValueError(f"Missing records from {source}")
    print(f"{test} matched {sum(sources.values())} records across {len(sources)} sources, {len(orig):,} bytes")


if __name__ == "__main__":
    compare("animbp", raw_records())
