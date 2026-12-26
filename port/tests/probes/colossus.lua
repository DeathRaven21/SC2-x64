-- Private offline campaign probe. Use after campaign.lua on SC2_CA_I02.
-- Supply dialogue replies, factory losses and damage events only.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    emit('SC2COL '..s)
end
local reset = ResetSyncTable
local replies = {}
function ResetSyncTable()
    local tick = GetGameTick()
    if Sync and Sync.PlayMFDMovie then
        local id = Sync.PlayMFDMovie.ID
        log('MOVIE '..tick..' '..tostring(id))
        replies[tick+6] = id
        Sync.PlayMFDMovie = nil
    end
    if replies[tick] then
        import('/lua/sim/SimCallbacks.lua').DoCallback('OnMovieFinished',replies[tick],{})
        replies[tick] = nil
    end
    if Sync and Sync.ObjectivesUpdateTable then
        for _,v in ipairs(Sync.ObjectivesUpdateTable) do
            if tick > 946 and (v.updateField == "progress" or v.updateField == "complete") then
                log('GOAL '..tick..' '..v.tag..' '..v.updateField..' '..tostring(v.updateData))
            end
        end
    end
    reset()
end
local function count(a,cat)
    local n=0
    for _,unit in ArmyBrains[a]:GetListOfUnits(cat,false) do
        if not unit:IsDead() then n=n+1 end
    end
    return n
end
local function sample(c,mark)
    local v={}
    for _,cat in {categories.uib0102,categories.uib0701} do
        for a=1,2 do table.insert(v,tostring(count(a,cat))) end
    end
    log('BASE '..GetGameTick()..' '..mark..' '..c:GetHealth()..' '..table.concat(v,' '))
end
local function trial()
    while GetGameTick()<1190 do WaitTicks(1) end
    local i=ScenarioInfo
    while not i.M2_obj10 and GetGameTick()<1220 do WaitTicks(1) end
    log('START '..GetGameTick()..' '..tostring(i.M1_obj10.Complete)..' '..table.getn(i.P2_ObjectiveUnits))
    if not i.M2_obj10 then log('NO TARGETS') return end
    for k,u in ipairs(i.P2_ObjectiveUnits) do
        log('FACTORY '..GetGameTick()..' '..k..' '..u:GetUnitId()..' '..u:GetEntityId())
        u:Kill(nil,'Normal',0)
        WaitTicks(10)
    end
    while not i.M2_obj20 and GetGameTick()<1590 do WaitTicks(1) end
    if not i.M2_obj20 then log('NO COLOSSUS') return end
    local c=i.P2_Colossus
    log('REVEAL '..GetGameTick()..' '..tostring(i.M2_obj10.Complete)..' '..c:GetUnitId())
    sample(c,'start')
    for k,h in ipairs({42600,42000,41990,41400,41000}) do
        c:OnDamage(i.PLAYER_CDR,c:GetHealth()-h,Vector(0,0,0),'Normal')
        for j=0,5 do
            sample(c,k..'-'..j)
            WaitTicks(1)
        end
    end
    WaitTicks(10)
    sample(c,'end')
    log('END '..GetGameTick()..' '..tostring(c:IsDead()))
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
