-- Local harness. Wait for replay playback to reach its final frame.
local original = OnSync
local tracking = false
function OnSync()
    original()
    if not tracking and SessionIsReplay() then
        tracking = true
        LOG('SC2REVERSE playback')
        ForkThread(function()
            local previous = -1
            local idle = 0
            while true do
                WaitSeconds(0.5)
                local t = GameTick()
                if t == previous then idle = idle+1 else idle = 0 end
                previous = t
                if t >= 7017 or idle >= 45 then
                    LOG('SC2REVERSE finishing ' .. tostring(t) .. ' ' .. tostring(idle))
                    WaitSeconds(3)
                    LOG('SC2REVERSE done ' .. tostring(GameTick()))
                    ExitApplication()
                    break
                end
            end
        end)
    end
end
