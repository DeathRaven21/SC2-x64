-- Private offline C03 trial. Observe the station and the first wave of attackers.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    if GetGameTick()<=574 then emit('SC2STATION '..s) end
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
    while GetGameTick()<75 do WaitTicks(1) end
    local u=i.ALLY01_Station
    local b=ArmyBrains[1]
    local h=ArmyBrains[i.ARMY_ENEM01]
    log('OPEN '..GetGameTick()..' '..u:GetEntityId()..' '..u:GetArmy()..' '..i.PLAYER_CDR:GetEntityId())
    for j=0,96 do
        local n=h:GetCurrentUnits(categories.LAND * categories.MOBILE)
        log(string.format('STEP %d %d %d %d %.9g %.9g %.9g %.9g', GetGameTick(), h:GetArmyIndex(),n,
            h:GetCurrentUnits(categories.scb9001),u:GetHealth(),b:GetEconomyStored('RESEARCH'),
            b:GetEconomyStored('MASS'),b:GetEconomyStored('ENERGY')))
        WaitTicks(6)
    end
    log('END '..GetGameTick()..' '..tostring(i.P1_StreamAllowed)..' '..tostring(i.P1_StreamStage))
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
