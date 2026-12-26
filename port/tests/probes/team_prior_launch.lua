-- Isolated eight-army trial. Same teams and armies as the private offline save.
local setup=SetupCommandLineSkirmish
SetupCommandLineSkirmish=function(scenario,isPerfTest)
    local s=setup(scenario,isPerfTest)
    local starts={1,6,5,8,3,4,2,7}
    local opts=s.scenarioInfo.Options
    opts.FogOfWar='none'
    opts.GameSpeed='fast'
    opts.TeamSpawn='random'
    opts.Victory='demoralization'
    opts.NoRushOption='Off'
    s.RandomSeed=73531
    for i,row in ipairs(s.teamInfo) do
        if i<=8 then
            row.ArmyName='ARMY_'..tostring(starts[i])
            row.Faction=1+math.mod(i-1,3)
            row.Team=i<=4 and 2 or 3
            row.ArmyColor=i-1
            row.PlayerColor=i-1
            if i>1 then row.AIPersonality=i==8 and 'Cheat' or 'Normal' end
            LOG(string.format('SC2PRE S %d %s %s %s %s %s %s',i,tostring(row.ArmyName),tostring(row.Faction),tostring(row.Team),tostring(row.PlayerColor),tostring(row.Human),tostring(row.AIPersonality)))
        end
    end
    LOG('SC2PRE SEED '..tostring(s.RandomSeed))
    return s
end
