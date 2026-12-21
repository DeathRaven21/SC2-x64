"""Compare commands using the supplied script task classes and state machine."""
from collections import Counter
from zipfile import ZipFile

from check_wreckage import GAME, compare


def scripts():
    with ZipFile(GAME / "gamedata" / "uncompiled_lua.old") as archive:
        def source(path):
            return archive.read(f"uncompiled/lua/{path}.lua").replace(b"\r", b"")
        yield b"do"
        yield source("system/class")
        yield b"end"
        # globalInit performs this conversion for all game classes.
        yield b"""ConvertCClassToLuaClass(moho.ScriptTask_Methods)
local modules={}
function import(path) return assert(modules[path],path) end
function SecondsPerTick() return .1 end
do"""
        yield source("sim/tasks/ScriptTask")
        # TargetLocation imports the result constants from the shorter path.
        yield b"""end
modules['/lua/sim/tasks/ScriptTask.lua']={ScriptTask=ScriptTask,AIRESULT=AIRESULT,TASKSTATUS=TASKSTATUS}
modules['/lua/sim/ScriptTask.lua']=modules['/lua/sim/tasks/ScriptTask.lua']"""
        for name in ("TargetLocation", "EnhanceTask"):
            yield b"do"
            yield source("sim/tasks/" + name)
            yield b"end"
            yield f"modules['/lua/sim/tasks/{name}.lua']={{{name}={name}}}".encode()
    # Supply deterministic work, pause and movement inputs to the real tasks.
    yield b"""
unit={}
function unit:OnTargetLocation(pos)
    assert(pos==data.Location)
    log=log..'target'..pos[1]..'/'..pos[3]
end
function unit:SetWorkProgress(p)
    self.reported=p
    log=log..'w'..math.floor(p*10000)
end
function unit:SetUnitState(state,b)
    self[state]=b
    log=log..state..(b and '+' or '-')
end
function unit:IsMobile() return self.mobile end
function unit:IsMoving() return self.moving end
function unit:GetNavigator() return self end
function unit:AbortMove()
    log=log..'stop'
    self.moving=false
end
function unit:IsPaused()
    if self.pause==0 then return false end
    self.pause=self.pause-1
    log=log..'pause'
    return true
end
function unit:GetResourceConsumed()
    self.requests=self.requests+1
    if self.requests%6==0 then return 0 end
    return self.rate
end
function unit:GetBuildRate() return self.build end
function unit:OnBuildProgress(a,b)
    assert(self.reported==a and a<b)
    log=log..'progress'
end
function beginCase(n)
    log=''
    assert(not unit.Enhancing and not unit.Upgrading)
    unit.WorkProgress=0
    unit.WorkItemBuildTime=3+n%13
    unit.build=3+n%11
    unit.rate=(1+n%4)*.25
    unit.requests=0
    unit.pause=n%3
    unit.mobile=n%4~=2
    unit.moving=n%7<3
    data={TaskName=n%3==0 and 'TargetLocation' or 'EnhanceTask',Location={n,0,2*n}}
end
"""


def main():
    count = 384
    trace = compare(count, "cmdscript", scripts())
    events = Counter()
    lines = trace.splitlines()[-count:]
    if len(lines) != count:
        raise AssertionError("Incomplete command run")
    for i, line in enumerate(lines):
        index, path, body = line.split(b" ")
        if int(index) != i or not path.startswith(b"0,/lua/sim/tasks/"):
            raise AssertionError(line)
        *values, log = body.split(b",")
        result = int(values.pop(), 16)
        steps = [tuple(int(v, 16) for v in values[j:j + 4]) for j in range(0, len(values), 4)]
        if any(s[2:] != (0, 0) for s in steps):
            raise AssertionError((i, steps))
        events["ticks"] += len(steps)
        if i % 3 == 0:
            if (not path.endswith(b"TargetLocation.lua") or steps != [(0xffffffff, 1, 0, 0)] or
                    result != 1 or log != f"target{i}/{2*i}".encode()):
                raise AssertionError(line)
            events["target"] += 1
            continue
        cancel = i % 6 == 5
        if (not path.endswith(b"EnhanceTask.lua") or result != (2 if cancel else 1) or
                not log.startswith(b"w0Enhancing+Upgrading+") or
                not log.endswith(b"Enhancing-Upgrading-w0") or
                (b"stop" in log) != (i % 4 != 2 and i % 7 < 3) or
                (cancel and len(steps) != 3) or
                (not cancel and (steps[-1][0] != 0xffffffff or b"progress" not in log))):
            raise AssertionError(line)
        events["cancelled" if cancel else "enhanced"] += 1
    print("PASS cmdscript supplied", count, dict(events), len(trace), "bytes")


if __name__ == "__main__":
    main()
