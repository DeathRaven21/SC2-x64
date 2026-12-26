-- Local harness. Exercise the PC replay controls without sending orders.
local initial = OnSync
local started = false
local function sample(step)
    LOG(string.format('SC2VIEW %s %d %d %d %d %d',step,GameTick(),
        SessionIsReplay() and 1 or 0,SessionIsPaused() and 1 or 0,GetGameSpeed(),GetFocusArmy()))
end
local function follow(army, step)
    SetFocusArmy(army)
    local timeout = 0
    while GetFocusArmy() ~= army and timeout < 24 do
        WaitSeconds(0.25)
        timeout = timeout + 1
    end
    sample(step)
end
local function controls()
    sample('start')
    SessionTogglePause()
    for i=1,3 do
        WaitSeconds(0.45)
        sample('hold')
    end
    SessionTogglePause()
    WaitSeconds(0.5)
    sample('resume')
    follow(1,'first')
    follow(2,'second')
    follow(1,'again')
    SetGameSpeed(10)
    WaitSeconds(1.25)
    sample('faster')
    local idle = 0
    local last = -1
    while GameTick() < 486 and idle < 12 do
        WaitSeconds(0.5)
        if GameTick() == last then idle = idle+1 else idle = 0 end
        last = GameTick()
    end
    sample('finish')
    for i=1,6 do
        WaitSeconds(0.45)
        sample('held')
    end
    LOG('SC2VIEW leaving')
    ExitGame()
end
function OnSync()
    initial()
    if not started and SessionIsReplay() and GameTick() >= 12 then
        started = true
        ForkThread(controls)
    end
end
