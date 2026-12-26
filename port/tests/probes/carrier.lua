-- Offline C05 trial. Observe the three carrier patrols and their stored aircraft.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    if GetGameTick()<=845 then emit('SC2CARRIERS '..s) end
end
local replies = {}
local reset = ResetSyncTable
function ResetSyncTable()
    local t = GetGameTick()
    if Sync and Sync.PlayMFDMovie then
        local id = Sync.PlayMFDMovie.ID
        log('MOVIE '..t..' '..id)
        replies[t+6] = id
        Sync.PlayMFDMovie = nil
    end
    if replies[t] then
        import('/lua/sim/SimCallbacks.lua').DoCallback('OnMovieFinished',replies[t],{})
        replies[t] = nil
    end
    if Sync and Sync.ObjectivesUpdateTable then
        for _,v in Sync.ObjectivesUpdateTable do
            if v.updateField=='progress' then log("GOAL "..t.." "..v.tag.." "..v.updateData) end
        end
    end
    reset()
end
local function trial()
    local i=ScenarioInfo
    local carrier=import('/lua/sim/ScenarioFramework/ScenarioGameUtilsCarrier.lua')
    while GetGameTick()<50 do WaitTicks(1) end
    local ships={i.P1_ENEM01_Carrier_01,i.P1_ENEM01_Carrier_02,i.P1_ENEM01_Carrier_03}
    for j=0,31 do
        for k,u in ships do
            local p=u:GetPosition()
            log(string.format("SHIP %d %d %d %d %d %d %.9g %.9g",GetGameTick(),k,u:GetEntityId(),
                carrier.GetStoredAliveChildCount(u),carrier.GetMaxAliveChildCount(u),u:GetHealth(),p[1],p[3]))
        end
        if j<31 then WaitTicks(26) end
    end
end
if SC2_TEST_LOG then
    ForkThread(trial)
else
    local initial=BeginSession
    function BeginSession()
        initial()
        ForkThread(trial)
    end
end
