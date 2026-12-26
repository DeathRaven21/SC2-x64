-- Local harness. Check for two active players and entering the world at tick 30.
local old = OnSync
local complete = false
local ending = false
function OnSync()
    old()
    if not complete and GetGameTimeSeconds() >= 3 then
        complete = true
        local t = GetArmiesTable()
        local s = SessionGetScenarioInfo()
        LOG("SC2TITLE WORLD "..tostring(s.map).." "..tostring(t.numArmies).." "..tostring(t.focusArmy).." "..tostring(GetGameTimeSeconds()))
        for i,a in ipairs(t.armiesTable) do
            LOG("SC2TITLE ARMY "..tostring(i).." "..tostring(a.name).." "..tostring(a.human).." "..tostring(a.faction).." "..tostring(a.outOfGame))
        end
    end
    if not ending and GetGameTimeSeconds() >= 5 then
        ending = true
        LOG("SC2TITLE EXIT")
        ExitApplication()
    end
end
