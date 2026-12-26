-- Isolated eight-army trial. Load as the SinglePlayerLaunch hook in place of launch.lua.
local setup = SetupCommandLineSkirmish
SetupCommandLineSkirmish = function(scenario,isPerfTest)
    local session = setup(scenario,isPerfTest)
    local starts = {3,1,5,7,4,2,6,8}
    local rules = session.scenarioInfo.Options
    rules.FogOfWar = 'explored'
    rules.GameSpeed = 'fast'
    rules.TeamSpawn = 'random'
    rules.Victory = 'sandbox'
    rules.NoRushOption = '20'
    for i,row in ipairs(session.teamInfo) do
        if i <= 8 then
            row.ArmyName = 'ARMY_' .. tostring(starts[i])
            row.Faction = 1+math.mod(i-1,3)
            row.Team = i <= 4 and 2 or 3
            if i > 1 then row.AIPersonality = 'Normal' end
        end
    end
    LOG('SC2PAIR SEED ' .. tostring(session.RandomSeed))
    for i,row in ipairs(session.teamInfo) do
        LOG(string.format('SC2PAIR S %d %s %s %s %s %s %s',i,tostring(row.ArmyName),tostring(row.Faction),
                          tostring(row.Team),tostring(row.PlayerColor),tostring(row.Human),tostring(row.AIPersonality)))
    end
    return session
end
