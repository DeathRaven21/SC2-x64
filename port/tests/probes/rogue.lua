-- Private offline C02 trial. Verify a Rogue Engineer capture and the Master Thief award.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    if GetGameTick()<=615 then emit('SC2ROGUE '..s) end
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
    while GetGameTick()<125 do WaitTicks(1) end
    local i=ScenarioInfo
    local b=ArmyBrains[1]
    local c=i.PLAYER_CDR
    local x,z=431,568
    local unit=CreateUnitHPR('ucl0002','ARMY_ENEM01',x,GetSurfaceHeight(x,z),z,0,0,0)
    unit:SetCanTakeDamage(false)
    local before=b:GetCurrentUnits(categories.ucl0002)
    log('ORDER '..GetGameTick()..' '..c:GetEntityId()..' '..unit:GetEntityId()..' '..before)
    IssueCapture({c},unit)
    local won=false
    for j=0,440 do
        local owner=b:GetCurrentUnits(categories.ucl0002)
        local done=i.H1_obj10 and i.H1_obj10.Complete or false
        if j%4==0 or owner>before and not won or won then
            log(string.format("STEP %d %d %d %s %s %s %.9g",GetGameTick(),j,owner,tostring(unit:IsDead()),
                tostring(i.EnemyEngineerCaptured or false),tostring(done),b:GetEconomyStored("RESEARCH")))
        end
        if not won and owner>before then won=j end
        if won and j>=won+80 then break end
        WaitTicks(1)
    end
    log('END '..GetGameTick()..' '..tostring(i.EnemyEngineerCaptured)..' '..tostring(i.H1_obj10 and i.H1_obj10.Complete))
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
