-- Local harness. End only this private mission.
local original=OnSync
local done=false
function OnSync()
    local ready=Sync.LoadAllowPlayerReady
    original()
    if ready then
        ForkThread(function()
            WaitSeconds(1)
            if SessionIsPaused() then SessionResume() end
            SetGameSpeed(10)
        end)
    end
    if not done and GetGameTimeSeconds()>86 then
        done=true
        LOG("SC2CARRIERS EXIT")
        ExitApplication()
    end
end
