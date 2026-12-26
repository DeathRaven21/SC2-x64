-- Private offline C01 shield research, construction and protection.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    if GetGameTick()<=2800 then emit('SC2BRAIN '..s) end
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
    while GetGameTick()<75 do WaitTicks(1) end
    local i=ScenarioInfo
    local b=ArmyBrains[1]
    local c=i.PLAYER_CDR
    local brain=i.P1_PLAYER_Brain
    local names={'CBB_BUILDTIME','CBB_HEALTH','CBU_SHIELDGENERATOR'}
    local prices={2,4,5}
    local index=1
    local nextOrder=0
    local started=false
    local finished=false
    local shield=-1
    local ready=false
    local function sample(t)
        local p=c:GetPosition()
        log(string.format('STEP %d %d %.9g %.9g %.9g %.9g %.9g %.9g %d %s',t,index,p[1],p[3],brain:GetHealth(),
            b:GetEconomyStored('RESEARCH'),b:GetEconomyStored('MASS'),b:GetEconomyStored('ENERGY'),shield,tostring(ready)))
    end
    log('OPEN '..GetGameTick()..' '..c:GetEntityId()..' '..brain:GetEntityId()..' '..brain:GetHealth())
    while GetGameTick()<=3300 do
        local t=GetGameTick()
        if not started and i.S1_obj10 then
            started=true
            log('RESEARCH '..t)
        end
        if started and t>=nextOrder and index<=3 and b:GetEconomyStored('RESEARCH')>=prices[index] then
            log('BUY '..t..' '..names[index])
            b:StartResearch(names[index],1)
            nextOrder=t+12
            index=index+1
        elseif index==4 and t>=nextOrder and b:HasResearched('CBU_SHIELDGENERATOR') then
            log('BUILD '..t..' ucb0202')
            IssueBuildMobile({c},Vector(476,GetSurfaceHeight(476,555),555),'ucb0202',{})
            index=5
        end
        local u=b:GetListOfUnits(categories.ucb0202,false)[1]
        if u and shield<0 then
            shield=u:GetEntityId()
            log("CREATE "..t.." "..shield)
        end
        if not finished and i.S2_obj10 and i.S2_obj10.Complete then
            finished=t
            ready=true
            log("SHIELD "..t.." "..shield)
        end
        if t%50==0 or finished and t<=finished+40 then sample(t) end
        if finished and t>=finished+45 then break end
        WaitTicks(1)
    end
    log('END '..GetGameTick()..' '..tostring(ready)..' '..tostring(brain:IsDead())..' '..tostring(c:IsDead()))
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
