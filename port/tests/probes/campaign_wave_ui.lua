-- Local harness. Observe the result and let the original UI process it.
local original = OnSync
local show = UIShowDialog
function UIShowDialog(text,label,response,a,b,c,d,e)
    LOG("SC2WAVE DIALOG "..tostring(text).." "..tostring(response))
    return show(text,label,response,a,b,c,d,e)
end
local done
function OnSync()
    local ready = Sync.LoadAllowPlayerReady
    local result = Sync.OperationComplete
    if result then
        LOG("SC2WAVE NOTICE "..tostring(GetGameTimeSeconds()).." "..tostring(result.opKey))
        ForkThread(function()
            WaitSeconds(2)
            LOG("SC2WAVE EXIT")
            ExitApplication()
        end)
        done = true
    end
    original()
    if result then LOG("SC2WAVE FINISHED") end
    if ready then
        ForkThread(function()
            WaitSeconds(1)
            if SessionIsPaused() then SessionResume() end
        end)
    end
    if not done and GetGameTimeSeconds() > 990 then
        done = true
        LOG("SC2WAVE TIMEOUT")
        ExitApplication()
    end
end
