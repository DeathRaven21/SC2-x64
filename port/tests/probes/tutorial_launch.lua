-- Local harness. Use the same player seat and tutorial flag as the menu.
local start=SetupCampaignSession
function SetupCampaignSession(scenario,difficulty,inFaction,campaignFlowInfo,isTutorial)
    if not string.find(string.lower(scenario.map),"/sc2_ca_tut_") then
        return start(scenario,difficulty,inFaction,campaignFlowInfo,isTutorial)
    end
    local session=start(scenario,difficulty,1,campaignFlowInfo,true)
    session.RandomSeed=73531
    LOG("SC2TUT START "..scenario.map.." "..session.RandomSeed.." "..table.getn(session.teamInfo).." "..difficulty)
    return session
end
