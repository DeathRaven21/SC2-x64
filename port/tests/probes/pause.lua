-- Local harness. Observe a real pause from the game UI's independent clock.
local previousSync = OnSync
local started = false
local leaving = false
local function log(action)
    LOG(string.format('SC2PAUSE %s %d %d',action,GameTick(),SessionIsPaused() and 1 or 0))
end
function OnSync()
    previousSync()
    if not started and GameTick() >= 32 then
        started = true
        ForkThread(function()
            log('request')
            SessionRequestPause()
            for i=1,4 do
                WaitSeconds(0.4)
                log('hold')
            end
            SessionResume(true)
            log('resume')
        end)
    end
    if started and not leaving and GameTick() >= 160 then
        leaving = true
        log('finish')
        ExitApplication()
    end
end
