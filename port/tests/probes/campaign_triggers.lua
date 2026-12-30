-- Observe mission script changes under the same controlled inputs on PC and the port.
local onPC=not SC2_TEST_LOG
local emit=SC2_TEST_LOG or LOG
local done=false
local function mark(key, ...)
    if done then return end
    local row={'SC2STAGE',key,tostring(GetGameTick())}
    for j,v in ipairs({...}) do table.insert(row,tostring(v)) end
    emit(table.concat(row,' '))
    if key=='END' then
        done=true
        if onPC and Sync then Sync.SC2StageComplete=true end
    end
end
local function at(t)
    while GetGameTick()<t do WaitTicks(1) end
end
local function state(o)
    if not o then return '-' end
    if o.Complete then return 'done' end
    if o.Active then return 'active' end
    return 'closed'
end
local function points()
    return ArmyBrains[1]:GetEconomyStored('RESEARCH')
end

-- Acknowledge each portrait line six ticks after it was dispatched.
-- This isolates trigger timing from real-time device and movie latency.
-- The user layer already owns a copy of Sync when ResetSyncTable runs.
-- Its timer can finish a short line before the controlled reply. Only
-- intercept the IDs owned by this probe, in this one test session.
local controlled={}
local finishMovie
local function ownMovieReplies()
    local callbacks=import('/lua/sim/SimCallbacks.lua')
    local send=callbacks.DoCallback
    finishMovie=function(id)
        send('OnMovieFinished',id,{})
        if not done then emit('SC2CLOCK REPLY '..GetGameTick()..' '..id) end
    end
    callbacks.DoCallback=function(name,data,...)
        if name=='OnMovieFinished' and controlled[data] then return end
        return send(name,data,...)
    end
    emit('SC2CLOCK START')
end
local replies={}
local reset=ResetSyncTable
function ResetSyncTable()
    local t=GetGameTick()
    if Sync and Sync.PlayMFDMovie then
        local id=Sync.PlayMFDMovie.ID
        mark('MOVIE',id)
        controlled[id]=true
        replies[t+6]=id
    end
    if replies[t] then
        finishMovie(replies[t])
        replies[t]=nil
    end
    if Sync and Sync.ObjectivesUpdateTable then
        for _,v in Sync.ObjectivesUpdateTable do
            if v.updateField=='progress' then mark('GOAL',v.tag,v.updateData) end
        end
    end
    reset()
end

-- U02. Complete the gunship and outpost objectives separately.
local function outpost()
    local i=ScenarioInfo
    local function snap()
        return state(i.M1_obj10)..' '..state(i.M1_obj20)..' '..state(i.M2_obj10)..' '..state(i.S2_obj10)
    end
    at(160)
    local guns=i.P2_ObjectiveAirUnits
    local base=i.P1_EnemyObjStructures
    mark('START',snap(),table.getn(guns),table.getn(base),points())
    local function hit(group)
        local count=0
        for _,u in ipairs(group) do
            if not u:IsDead() then
                count=count+1
                mark('HIT',u:GetEntityId(),u:GetUnitId())
                u:Kill(nil,'Normal',0)
                WaitTicks(4)
            end
        end
        mark('CLEARED',count,snap(),points())
    end
    at(170)
    hit(guns)
    at(280)
    hit(base)
    local previous=''
    for t=GetGameTick(),1180 do
        at(t)
        local row=snap()
        if row~=previous then mark('PHASE',row,points()) previous=row end
    end
    mark('END',snap(),table.getn(i.P2_PrimaryObjectiveFactories or {}),points())
end

-- U04. Break the first takeover after two of the six buildings switch armies.
local function takeover()
    local i=ScenarioInfo
    local function owners()
        local s=''
        for j,v in ipairs(i.SE_Gantry_Buildings) do s=s..tostring(v.unit:GetArmy()) end
        return s
    end
    at(180)
    mark('START',state(i.S1_obj10),owners(),points())
    local function hit(u)
        mark('HIT',u:GetEntityId(),u:IsDead())
        if not u:IsDead() then u:Kill(nil,'Normal',0) end
    end
    hit(i.P1_SEFatboy01)
    at(205)
    hit(i.P1_SEFatboy02)
    at(360)
    local function place(n)
        local x,z=520+n*4,833
        return CreateUnitHPR('uul0103','ARMY_PLAYER',x,GetSurfaceHeight(x,z),z,0,0,0)
    end
    local troops={}
    for n=1,5 do troops[n]=place(n) end
    mark('ENTER',state(i.S1_obj10),state(i.S2_obj10),owners(),points())
    at(385)
    local removed=0
    for _,u in ipairs(ArmyBrains[2]:GetListOfUnits(categories.ALLUNITS,false)) do
        local p=u:GetPosition()
        if not u:IsDead() and p[1]>495.5 and p[1]<593.5 and p[3]>770.5 and p[3]<869.5 then
            u:Destroy()
            removed=removed+1
        end
    end
    mark('CLEAR',removed,owners())
    local old=''
    local withdrew=false
    local retry=false
    for t=385,870 do
        at(t)
        local s=owners()
        local row=s..' '..state(i.S2_obj10)..' '..state(i.S3_obj10)
        if row~=old then mark('TAKE',row) old=row end
        if not withdrew and string.sub(s,1,2)=='55' then
            mark('LEAVE',troops[5]:GetEntityId())
            troops[5]:Destroy()
            withdrew=true
        elseif withdrew and not retry and not string.find(s,'5') then
            retry=t+35
            mark('RESET',s)
        elseif t==retry then
            troops[5]=place(5)
            mark('RETURN',troops[5]:GetEntityId())
        end
    end
    mark('END',owners(),state(i.S2_obj10),state(i.S3_obj10),points())
end

-- U05. Observe the evacuation clock and the order in which the follow-up goals appear.
local function silos()
    local i=ScenarioInfo
    local function live(u)
        if not u then return '-' end
        if u:IsDead() then return 'dead' end
        return tostring(u:GetEntityId())
    end
    local function hit(u)
        local threshold=math.floor(u:GetMaxHealth()/100)
        mark('HIT',u:GetEntityId(),u:GetUnitId(),u:GetHealth(),threshold)
        u:SetHealth(i.PLAYER_CDR,threshold+1)
        -- The scenario checks health before subtracting the current hit.
        u:OnDamage(i.PLAYER_CDR,2,Vector(0,0,0),'Normal')
        mark('BELOW',u:GetHealth(),i.VictoryTracker or 0)
        u:OnDamage(i.PLAYER_CDR,1,Vector(0,0,0),'Normal')
    end
    at(170)
    local old=''
    for t=170,8080 do
        at(t)
        if t==7300 then hit(i.P1_ENEM01_NukeLauncher1)
        elseif t==7575 then hit(i.P1_ENEM01_NukeLauncher2) end
        if t%200==0 and i.PLAYER_CDR and not i.PLAYER_CDR:IsDead() then
            mark('DEFEND',i.PLAYER_CDR:GetHealth(),points())
        end
        local row=state(i.M1_obj10)..' '..state(i.M2_obj10)..' '..state(i.M3_obj10)
            ..' '..tostring(i.P1_AllowTransports)..' '..live(i.EnemyCommander)
            ..' '..live(i.P1_ENEM01_NukeLauncher1)..' '..live(i.P1_ENEM01_NukeLauncher2)..' '..tostring(i.VictoryTracker or 0)
        if row~=old then mark('PHASE',row) old=row end
    end
    mark('END',old,points())
end

-- U06. Enter the allied base and bring down the three reactor switches.
local function relays()
    local i=ScenarioInfo
    at(175)
    local u=CreateUnitHPR('uul0103','ARMY_PLAYER',471,GetSurfaceHeight(471,449),449,0,0,0)
    mark('ENTRY',u:GetEntityId(),state(i.M1_obj10))
    local function status(v)
        if not v then return '-' end
        if v:IsDead() then return 'dead' end
        return tostring(v:GetHealth())
    end
    local function strike(v)
        mark('HIT',v:GetEntityId(),v:GetUnitId(),v:GetHealth())
        v:SetHealth(i.PLAYER_CDR,100)
        v:OnDamage(i.PLAYER_CDR,15,Vector(0,0,0),'Normal')
    end
    local old=''
    for t=175,1825 do
        at(t)
        if t==690 then strike(i.P2_ReactorSwitch_West)
        elseif t==905 then strike(i.P2_ReactorSwitch_Central)
        elseif t==1180 then strike(i.P2_ReactorSwitch_East) end
        local row=state(i.M1_obj10)..' '..state(i.M2_obj10)..' '..state(i.M3_obj10)
            ..' '..status(i.P2_ReactorSwitch_West)..' '..status(i.P2_ReactorSwitch_Central)
            ..' '..status(i.P2_ReactorSwitch_East)..' '..status(i.P2_ReactorStructure)
        if row~=old then
            mark('PHASE',row)
            old=row
        end
    end
    mark('END',old,points())
end

-- I01. Compare the blockade health warning and the last of 36 ships.
local function blockade()
    local i=ScenarioInfo
    at(190)
    local ships=i.EnemyArmada
    local gate=i.Block03
    local function afloat()
        local n=0
        for _,u in ipairs(ships) do if not u:IsDead() then n=n+1 end end
        return n
    end
    local function hit(u)
        if not u:IsDead() then
            mark('SHIP',u:GetEntityId(),u:GetUnitId())
            u:Kill(nil,'Normal',0)
        end
    end
    mark('START',state(i.M1_obj10),table.getn(ships),afloat(),gate:GetHealth(),gate:GetMaxHealth())
    local enemy=ships[1]
    local half=gate:GetMaxHealth()/2
    gate:SetHealth(enemy,half+10)
    at(211)
    mark('BEFORE',gate:GetHealth(),state(i.M1_obj10))
    gate:OnDamage(enemy,25,Vector(0,0,0),'Normal')
    at(232)
    mark('AFTER',gate:GetHealth(),state(i.M1_obj10),gate:GetHealthPercent(),gate:GetBlueprint().Defense.MaxHealth)
    -- The second hit starts with health below half and triggers the warning.
    at(240)
    gate:OnDamage(enemy,1,Vector(0,0,0),'Normal')
    mark('WARN',gate:GetHealth())
    local last=table.getn(ships)
    for k=1,last-1 do
        at(285+k*13)
        hit(ships[k])
    end
    at(970)
    mark('LONE',afloat(),state(i.M1_obj10),gate:GetHealth())
    at(1050)
    hit(ships[last])
    for t=1050,1090 do
        at(t)
        if t==1050 or t==1051 or t==1055 or t==1060 or t==1070 then
            mark('RESULT',afloat(),state(i.M1_obj10),table.getn(i.AssignedObjectives.VictoryCallbackList or {}))
        end
    end
    mark('END',afloat(),state(i.M1_obj10),gate:GetHealth(),points())
end

local function trial()
    ownMovieReplies()
    local map=string.upper(ScenarioInfo.map or '')
    if string.find(map,'/SC2_CA_U02/') then return outpost() end
    if string.find(map,'/SC2_CA_U04/') then return takeover() end
    if string.find(map,'/SC2_CA_U05/') then return silos() end
    if string.find(map,'/SC2_CA_U06/') then return relays() end
    if string.find(map,'/SC2_CA_I01/') then return blockade() end
    error('No controlled trial for this map')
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
