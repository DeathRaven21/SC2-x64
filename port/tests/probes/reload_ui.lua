-- Local harness. Use with resume, waypoints_restore or team_restore.
local old=OnSync
local finish
local done=false
function OnSync()
    old()
    local tick=GameTick()
    if not finish and tick>0 then
        local stops={[85]=505,[124]=1790,[2250]=2421,[4180]=4351,[5900]=6071,[18010]=18181}
        finish=assert(stops[tick],"Expected a private skirmish checkpoint")
        LOG("SC2LAB UI "..tostring(tick))
        SetGameSpeed(10)
    end
    if finish and not done and tick>=finish then
        done=true
        LOG("SC2LAB FINISH "..tostring(tick))
        ExitApplication()
    end
end
