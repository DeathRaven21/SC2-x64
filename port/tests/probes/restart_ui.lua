-- Local harness. Report actual loaded and restarted client sessions.
local prev=OnSync
local opening=true
local issued=false
local ending=false
local fresh=false
local function session(stage)
    local t=GetArmiesTable()
    local s=SessionGetScenarioInfo()
    LOG("SC2RESTART WORLD "..stage.." "..tostring(GameTick()).." "..tostring(s.map).." "..tostring(t.numArmies).." "..tostring(t.focusArmy).." "..tostring(SessionCanRestart()))
    for i,a in ipairs(t.armiesTable) do
        LOG("SC2RESTART ARMY "..stage.." "..tostring(i).." "..tostring(a.name).." "..tostring(a.human).." "..tostring(a.faction).." "..tostring(a.outOfGame))
    end
end
function OnSync()
    prev()
    local tick=GameTick()
    if opening and tick>=10 then
        opening=false
        fresh=tick<124
        session(fresh and "fresh" or "loaded")
    end
    if not issued and not fresh and tick>=144 then
        issued=true
        LOG("SC2RESTART REQUEST "..tostring(tick))
        RestartSession()
    end
    if not ending and ((fresh and tick>=30) or tick>=255) then
        ending=true
        LOG("SC2RESTART EXIT "..tostring(tick))
        ExitApplication()
    end
end
