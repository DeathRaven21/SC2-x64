-- Local harness. Observe the game's UI handling of the first objective.
local original = OnSync
local goal
local active
local done
function OnSync()
    local t = tostring(GetGameTimeSeconds())
    if Sync.LoadAllowPlayerReady then LOG("SC2OP UIREADY "..t.." "..tostring(SessionIsPaused())) end
    if Sync.DeactivateUI == false and not active then
        active = true
        LOG("SC2OP ACTIVE "..t)
        SetGameSpeed(10)
    end
    if Sync.ObjectivesTable then
        for k,o in pairs(Sync.ObjectivesTable) do
            LOG("SC2OP PANEL "..t.." "..tostring(k).." "..tostring(o.type).." "..tostring(o.title))
            if not goal then goal=GetGameTimeSeconds() end
        end
    end
    local ready = Sync.LoadAllowPlayerReady
    original()
    if ready then
        ForkThread(function()
            WaitSeconds(1)
            LOG("SC2OP CONTINUE "..tostring(GetGameTimeSeconds()).." "..tostring(SessionIsPaused()))
            if SessionIsPaused() then SessionResume() end
            WaitSeconds(3)
            LOG("SC2OP PROGRESS "..tostring(GetGameTimeSeconds()).." "..tostring(SessionIsPaused()))
        end)
    end
    if not done and ((goal and active and GetGameTimeSeconds()>24.3) or GetGameTimeSeconds()>45) then
        done=true
        LOG("SC2OP EXIT "..t)
        ExitApplication()
    end
end
