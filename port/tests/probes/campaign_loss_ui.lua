-- Local harness. Observe the result and let the original UI process it.
local original = OnSync
local show = UIShowDialog
function UIShowDialog(text,label,response,a,b,c,d,e)
    LOG("SC2LOSS DIALOG "..tostring(text).." "..tostring(response))
    return show(text,label,response,a,b,c,d,e)
end
local done
function OnSync()
    local ready = Sync.LoadAllowPlayerReady
    local result = Sync.OperationComplete
    local active = Sync.DeactivateUI == false
    if result then
        LOG("SC2LOSS NOTICE "..tostring(GetGameTimeSeconds()).." "..tostring(result.opKey))
        ForkThread(function()
            WaitSeconds(2)
            LOG("SC2LOSS EXIT")
            ExitApplication()
        end)
        done = true
    end
    original()
    if result then LOG("SC2LOSS FINISHED") end
    if ready then
        ForkThread(function()
            WaitSeconds(1)
            if SessionIsPaused() then SessionResume() end
        end)
    end
    if active then SetGameSpeed(10) end
    if not done and GetGameTimeSeconds() > 100 then
        done = true
        LOG("SC2LOSS TIMEOUT")
        ExitApplication()
    end
end
