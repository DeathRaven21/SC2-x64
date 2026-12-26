-- Observe the launch tables after the stock single-player setup.
local originalSetup = SetupCommandLineSkirmish
SetupCommandLineSkirmish = function(scenario,isPerfTest)
    local session = originalSetup(scenario,isPerfTest)
    LOG('SC2PAIR SEED ' .. tostring(session.RandomSeed))
    for i,row in ipairs(session.teamInfo) do
        LOG(string.format('SC2PAIR S %d %s %s %s %s %s %s',i,tostring(row.ArmyName),tostring(row.Faction),
                          tostring(row.Team),tostring(row.PlayerColor),tostring(row.Human),tostring(row.AIPersonality)))
    end
    return session
end
