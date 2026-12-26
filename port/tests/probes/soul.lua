-- Offline C04 trial. Observe the Sultan of Soul trigger with four active experimentals.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    if GetGameTick()<=525 then emit('SC2SOUL '..s) end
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
    while GetGameTick()<120 do WaitTicks(1) end
    local p=i.PLAYER_CDR:GetPosition()
    local b=ArmyBrains[i.ARMY_PLAYER]
    local first
    for t=120,360 do
        if t==125 or t==155 or t==185 or t==245 or t==275 then
            local x,z=p[1]+(t-200)*.4,p[3]+35
            local u=CreateUnitHPR("ucx0112","ARMY_PLAYER",x,GetSurfaceHeight(x,z)+15,z,0,0,0)
            log('CREATE '..GetGameTick()..' '..u:GetEntityId())
            if not first then first=u end
        elseif t==215 then
            log('REMOVE '..GetGameTick()..' '..first:GetEntityId())
            first:Destroy()
        end
        if t%5==0 or t>=270 and t<=315 then
            local won=i.H1_obj10 and i.H1_obj10.Complete or false
            log(string.format("STEP %d %d %s %.9g",GetGameTick(),b:GetCurrentUnits(categories.ucx0112),
                tostring(won),b:GetEconomyStored('RESEARCH')))
        end
        WaitTicks(1)
    end
    log('END '..GetGameTick()..' '..tostring(i.H1_obj10 and i.H1_obj10.Complete))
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
