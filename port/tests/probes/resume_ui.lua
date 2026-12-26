-- Local harness. Accelerate a controlled skirmish and exit after the probe.
local original = OnSync
local started,done = false,false
function OnSync()
    original()
    if not started and GameTick() >= 20 then
        started = true
        SetGameSpeed(10)
    end
    if GameTick() >= 1790 and not done then
        done = true
        ExitApplication()
    end
end
