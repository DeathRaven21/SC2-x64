-- Select separate teams for the two occupied seats, as in the player title test.
local originalSetup = SetupCommandLineSkirmish
SetupCommandLineSkirmish = function(scenario,isPerfTest)
    local session = originalSetup(scenario,isPerfTest)
    session.teamInfo[1].Team = 1
    session.teamInfo[2].Team = 2
    LOG('SC2PAIR SEED ' .. tostring(session.RandomSeed))
    for i,row in ipairs(session.teamInfo) do
        LOG(string.format('SC2PAIR S %d %s %s %s %s %s %s',i,tostring(row.ArmyName),tostring(row.Faction),
                          tostring(row.Team),tostring(row.PlayerColor),tostring(row.Human),tostring(row.AIPersonality)))
    end
    return session
end
