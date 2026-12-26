-- Local harness. Confirm a recording opens in the stock replay player.
local original = OnSync
local last = -1
local finished = false
function OnSync()
    original()
    local t = GameTick()
    if t ~= last and (t < 4 or math.mod(t,250) == 0) then
        LOG('SC2REVERSE step ' .. tostring(t) .. ' replay ' .. tostring(SessionIsReplay()))
    end
    last = t
    if t >= 1210 and not finished then
        finished = true
        LOG('SC2REVERSE done ' .. tostring(t))
        ExitApplication()
    end
end
