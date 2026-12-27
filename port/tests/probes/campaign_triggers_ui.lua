-- Local harness. Exit this private mission after the last observation.
local saved=OnSync
local exited=false
function OnSync()
    local ready=Sync.LoadAllowPlayerReady
    local complete=Sync.SC2StageComplete
    saved()
    if ready then
        ForkThread(function()
            WaitSeconds(1)
            if SessionIsPaused() then SessionResume() end
            SetGameSpeed(10)
        end)
    end
    if not exited and complete then
        exited=true
        LOG("SC2STAGE EXIT")
        ExitApplication()
    end
end
