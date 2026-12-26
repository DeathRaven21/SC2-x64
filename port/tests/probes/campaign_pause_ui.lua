-- Local harness. Observe a private offline campaign restore. This pauses,
-- resumes and closes the game. Use an early playable Prime Target save.
local first
local sync=OnSync
local started=false
local function note(phase,index)
    LOG(string.format('SC2UIPAUSE %s %d %d %.6f %.6f %s',phase,index,GameTick(),CurrentTime(),GetGameTimeSeconds(),tostring(SessionIsPaused())))
end
local function check()
    note('request',0)
    SessionRequestPause()
    for i=1,160 do
        WaitFrames(1)
        if SessionIsPaused() then break end
    end
    note('held',0)
    WaitSeconds(.9)
    note('settled',0)
    local done=false
    ForkThread(function()
        WaitSeconds(.35)
        note('timer',0)
        done=true
    end)
    for i=1,250 do
        WaitFrames(1)
        note('wait',i)
        if done and i>=32 then break end
    end
    SessionResume()
    note('resume',0)
    local from=GameTick()
    for i=1,160 do
        WaitFrames(1)
        if not SessionIsPaused() and GameTick()>from then break end
    end
    note('done',0)
    ExitApplication()
end
function OnSync()
    sync()
    if not first and GameTick()>0 then first=GameTick() end
    if first and not started and GameTick()>=first+15 then
        started=true
        ForkThread(check)
    end
end
