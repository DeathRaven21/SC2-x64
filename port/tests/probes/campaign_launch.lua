-- Pin the local seed and seat for one of the 18 campaign operations.
local setupCampaign = SetupCampaignSession
function SetupCampaignSession(scenario,difficulty,inFaction,campaignFlowInfo,isTutorial)
    local side = string.lower(scenario.map)
    local faction
    if string.find(side, "/sc2_ca_u0") then faction = 1
    elseif string.find(side, "/sc2_ca_c0") then faction = 2
    elseif string.find(side, "/sc2_ca_i0") then faction = 3
    else return setupCampaign(scenario,difficulty,inFaction,campaignFlowInfo,isTutorial) end
    local session = setupCampaign(scenario,difficulty,faction,campaignFlowInfo,false)
    session.RandomSeed = 73531
    local options = session.scenarioInfo.Options
    LOG(string.format("SC2OP START %s %d %d %d %s %s %s",scenario.map,
        session.RandomSeed,table.getn(session.teamInfo),options.Difficulty,
        tostring(options.NoNIS or false),tostring(options.FACampaignFaction),tostring(options.NoFMV or false)))
    return session
end
