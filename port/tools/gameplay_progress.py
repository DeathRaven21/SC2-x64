"""Read or update the offline skirmish gameplay checklist. No game process needed."""
import argparse
from collections import Counter
import csv
from datetime import datetime, timezone
import hashlib
import io
import json
import os
from pathlib import Path
import re
import sys
import time

HERE = Path(__file__).resolve().parent
PORT = HERE.parent
PLAN = PORT / "GAMEPLAY.tsv"
LOG = PORT / "GAMEPLAY_RESULTS.tsv"
FIELDS = "when build track result check criterion proof ref note".split()
TRACKS = ("pc", "native")
RESULTS = {"pass", "different", "partial", "failed", "pending"}


def rows(path, fields):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        table = csv.DictReader(stream, delimiter="\t")
        if table.fieldnames != fields:
            raise ValueError(f"Unexpected columns in {path.name}")
        for row in table:
            if None in row or any(not v or not v.strip() for v in row.values()):
                raise ValueError(f"Incomplete {path.name} row {table.line_num}")
            yield row


def criterion(check):
    return hashlib.sha256(check["criterion"].encode()).hexdigest()[:16]


def read_plan(path=PLAN):
    checks = {}
    for item in rows(path, ["id", "area", "label", "criterion"]):
        code = item["id"]
        if code in checks or not re.fullmatch("[a-z][a-z_0-9]*", code):
            raise ValueError(f"Duplicate or invalid check {code}")
        checks[code] = item
    if not checks:
        raise ValueError("The gameplay plan is empty")
    return checks


def validate(row):
    datetime.strptime(row["when"], "%Y-%m-%dT%H:%M:%SZ")
    if row["track"] not in TRACKS or row["result"] not in RESULTS:
        raise ValueError("Unknown track or result")
    if not re.fullmatch(r"[0-9a-f]{16}", row["criterion"]):
        raise ValueError("Invalid checklist revision")
    for name in (("proof", "ref") if row["track"] == "pc" else ("proof",)):
        if not re.fullmatch(r"[^/\\\t\n\r]+ [0-9a-f]{64}", row[name]):
            raise ValueError("Expected a filename and SHA-256 for " + name)
    if row["ref"].split()[-1] == row["proof"].split()[-1]:
        raise ValueError("Use distinct original and port evidence")
    if row["track"] == "native" and row["ref"] != "-":
        raise ValueError("Record original evidence on the PC track")


def percent(n, total):
    return round(100*n/total, 1) if total else 0


def measure(plan=PLAN, log=LOG):
    checks = read_plan(plan)
    last, latest, failures = {}, {}, {}
    if log.exists():
        for line, row in enumerate(rows(log, FIELDS)):
            validate(row)
            code = row["check"]
            if code not in checks:
                raise ValueError("Missing checklist entry " + code)
            key = code, row["track"]
            if key in last and row["when"] < last[key]["when"]:
                raise ValueError("Out-of-order result for " + code)
            last[key] = row
            # Preserve insertion order when a fix and a rerun share a second.
            latest[key] = (row["when"], line)
            if row["track"] == "native" and row["result"] in ("failed", "different"):
                failures[code] = latest[key]
    counts = {track: Counter() for track in TRACKS}
    for code, item in checks.items():
        for track in TRACKS:
            event = last.get((code, track))
            status = event["result"] if event else "pending"
            if event and event["criterion"] != criterion(item):
                status = "stale"
            item[track] = dict(status=status, event=event)
        # A later failed x64 run invalidates a prior match. A fresh PC
        # comparison is required to restore that credit after a fix.
        if (item["pc"]["status"] == "pass" and code in failures
                and failures[code] > latest[code, "pc"]):
            item["pc"]["status"] = "stale"
        # An exact comparison can explain a difference between two native
        # runs. Only link the results when one report covers both questions.
        # Neither score changes, and any subsequent difference needs review.
        pc, native = item["pc"], item["native"]
        item["paired_difference"] = (
            pc["status"] == "pass" and native["status"] == "different"
            and pc["event"]["build"] == native["event"]["build"]
            and pc["event"]["proof"] == native["event"]["proof"]
        )
        item["needs_x64_review"] = native["status"] != "pass" and not item["paired_difference"]
        for track in TRACKS:
            counts[track][item[track]["status"]] += 1
    total = len(checks)
    scores = {t: dict(passed=counts[t]["pass"], percent=percent(counts[t]["pass"], total),
                      remaining=total-counts[t]["pass"], counts=dict(counts[t])) for t in TRACKS}
    native_only = sum(i["native"]["status"] == "pass" and i["pc"]["status"] != "pass"
                      for i in checks.values())
    return dict(updated=max((stamp for stamp, _ in latest.values()), default=""), total=total,
                scores=scores, native_only=native_only, checks=list(checks.values()),
                x64_review=sum(i["needs_x64_review"] for i in checks.values()))


def summary(data, short=False):
    n = data["total"]
    def label(key):
        a = data["scores"][key]
        return f"{a['passed']}/{n} ({a['percent']:.1f}%)"
    line = (f"PC matches {label('pc')}    x64 checks passed {label('native')}"
            f"    x64 reviews open {data['x64_review']}")
    if short:
        return line
    output = ["SC2  /  OFFLINE SKIRMISH                                 GAMEPLAY CHECKS",
              "Updated " + (data["updated"] or "No results yet"), "", line, ""]
    output.append(f"{'Area':<30} {'PC match':>10} {'x64 pass':>10}    PC coverage")
    for area in dict.fromkeys(r["area"] for r in data["checks"]):
        group = [i for i in data["checks"] if i["area"] == area]
        k = len(group)
        a, b = [sum(i[t]["status"] == "pass" for i in group) for t in TRACKS]
        bar = "#" * int(16*a/k)
        output.append(f"{area:<30} {a:>6}/{k:<3} {b:>6}/{k:<3}    [{bar:<16}]")
    score = data["scores"]["pc"]
    differences = [c["label"] for c in data["checks"] if c["pc"]["status"] == "different"]
    paired = [c["label"] for c in data["checks"] if c["paired_difference"]]
    issues = [c["label"] for c in data["checks"]
              if c["native"]["status"] in ("failed", "different") and not c["paired_difference"]]
    output += ["", f"{score['remaining']} still need a PC match. {data['native_only']} passed only in x64."]
    if differences:
        output.append("Observed differences   " + ", ".join(differences))
    if issues:
        output.append("Open x64 issues        " + ", ".join(issues))
    if paired:
        output.append("Resolved x64 differences reproduced on PC    " + ", ".join(paired))
    output += ["", "Each check counts once. Percentages describe this checklist only.",
               "Campaign, multiplayer and code coverage are tracked separately."]
    return "\n".join(output)


def replace_file(path, data):
    if path.is_file():
        previous = path.read_bytes()
        if previous == data:
            return
        if path.suffix.lower() == ".html" and b"<title>SC2 x64 \xc2\xb7 Skirmish parity</title>" not in previous:
            raise ValueError("Choose an unused filename for the dashboard")
    tmp = path.with_name(path.name + f".{os.getpid()}.part")
    stream = tmp.open("xb")
    try:
        with stream:
            stream.write(data)
        tmp.replace(path)
    finally:
        tmp.unlink(missing_ok=True)


def evidence(path):
    path = Path(path)
    if not path.is_file() or path.stat().st_size == 0:
        raise ValueError("Missing or empty evidence " + path.name)
    with path.open("rb") as stream:
        digest = hashlib.file_digest(stream, "sha256").hexdigest()
    # Store only a filename and digest. Private path names stay on this PC.
    return path.name + " " + digest


def write_log(events, plan=PLAN, log=LOG):
    checks = read_plan(plan)
    # Keep the original log intact if any event or the existing log is bad.
    if log.exists():
        measure(plan, log)
    history = list(rows(log, FIELDS)) if log.exists() else []
    latest = {(r["check"], r["track"]): r for r in history}
    for record in events:
        event = dict(record)
        if event["check"] not in checks:
            raise ValueError("Unknown gameplay check " + event["check"])
        event["criterion"] = criterion(checks[event["check"]])
        if any(not v.strip() or any(c in v for c in "\r\n\t") for v in event.values()):
            raise ValueError("A result field is empty or contains a line break")
        validate(event)
        key = event["check"], event["track"]
        if key in latest and latest[key]["when"] > event["when"]:
            raise ValueError("Out-of-order result for " + event["check"])
        if latest.get(key) == event:
            continue
        history.append(event)
        latest[key] = event
    output = io.StringIO()
    writer = csv.DictWriter(output, FIELDS, delimiter="\t", lineterminator="\n")
    writer.writeheader()
    writer.writerows(history)
    replace_file(log, output.getvalue().encode("utf-8"))


def render(data):
    template = (HERE / "gameplay_report.html").read_text(encoding="utf-8")
    body = json.dumps(data, ensure_ascii=True, separators=(",", ":")).replace("<", r"\u003c")
    return template.replace("@@RESULTS@@", body).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    view = parser.add_mutually_exclusive_group()
    view.add_argument("--line", action="store_true")
    view.add_argument("--json", action="store_true")
    view.add_argument("--watch", nargs="?", const=30, type=int, metavar="SECONDS")
    parser.add_argument("--times", type=int, help="limit watch refreshes")
    parser.add_argument("--html", type=Path, help="refresh a standalone dashboard")
    parser.add_argument("--record", choices=TRACKS, help="append a reviewed test result")
    parser.add_argument("--result", choices=sorted(RESULTS))
    parser.add_argument("--checks", help="comma-separated checklist IDs")
    parser.add_argument("--build", help="source revision or build ID")
    parser.add_argument("--note", help="which fields were verified or differed")
    parser.add_argument("--proof", type=Path, help="local test output file")
    parser.add_argument("--reference", type=Path, help="original gameplay capture")
    args = parser.parse_args()
    if args.watch is not None and args.watch < 1:
        parser.error("Expected a positive refresh interval")
    if args.times is not None and (not args.watch or args.times < 1):
        parser.error("--times needs a watch interval and a positive count")
    if args.html and args.html.suffix.lower() != ".html":
        parser.error("Expected an HTML filename")
    if args.record:
        if not all((args.result, args.checks, args.build, args.note, args.proof)):
            parser.error("Provide --result, --checks, --build, --note and --proof")
        if args.record == "pc" and not args.reference:
            parser.error("Include --reference for PC comparisons")
        proof = evidence(args.proof)
        ref = evidence(args.reference) if args.reference else "-"
        if ref.split()[-1] == proof.split()[-1]:
            parser.error("Use distinct original and port evidence")
        stamp = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
        write_log([dict(when=stamp, track=args.record, result=args.result,
                        check=code.strip(), build=args.build, note=args.note, proof=proof, ref=ref)
                   for code in args.checks.split(",")])
    count = 0
    while True:
        data = measure()
        if args.html:
            replace_file(args.html, render(data))
        if args.watch and sys.stdout.isatty() and os.name == "nt":
            os.system("cls")
        print(json.dumps(data, indent=2) if args.json else summary(data, args.line))
        count += 1
        if not args.watch or (args.times and count >= args.times):
            break
        print(f"\nRefreshes every {args.watch} seconds. Close the window to stop.", flush=True)
        time.sleep(args.watch)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except (KeyError, ValueError, OSError, csv.Error) as exc:
        sys.exit(f"Gameplay report could not be updated. {exc}")
