"""Common framing checks for controlled campaign observations."""
import re

from check_opening_probe import require
from check_outcome_probe import difference


class CampaignTrial:
    def __init__(self, level, armies, faction, label, marker):
        self.operation = op = "SC2_CA_" + level
        self.pc = f"SC2OP START /maps/{op}/{op}.scmap 73531 {armies} 2 true {faction} true"
        self.native = f"new {op} tick 0 armies {armies} difficulty 2 skip 1"
        self.passed = f"stockmissions {label} passed"
        self.marker = marker + " "

    def events(self, text, pc, count):
        prefix = ("SC2OP START ", self.marker) if pc else ("new ", self.marker, "stockmissions ")
        start, end = (self.pc, self.marker+"EXIT") if pc else (self.native, self.passed)
        rows = (s.removeprefix("info: ") for s in text.splitlines())
        lines = [s for s in rows if s.startswith(prefix)]
        require(lines[:1] == [start] and lines[-1:] == [end], f"Incomplete {self.operation} trial")
        require(not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", text),
                "Unexpected callback failure")
        require(len(lines) == count+2, "Unexpected event count")
        previous = -1
        events = []
        for line in lines[1:-1]:
            require(line.startswith(self.marker), "Unexpected session boundary")
            event = line.removeprefix(self.marker)
            f = event.split()
            require(len(f) >= 2 and f[1].isdigit() and int(f[1]) >= previous, "Missing or unsorted tick")
            previous = int(f[1])
            events.append(event)
        return events

    def compare(self, parse, pc, native):
        left, right = parse(pc, True), parse(native)
        checks = difference(left, right)
        return dict(status="different" if checks["different"] else "match", operation=self.operation,
                    checks=checks, pc=left, x64=right)
