-- Private offline I04 handoff. Observe the surviving army's first volley.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    -- PC UI shutdown can run a few ticks ahead of its exit request.
    if GetGameTick()<=1005 then emit('SC2GUN '..s) end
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
    -- Let the normal build trigger register the map's northern cannon
    -- before inflicting the non-fatal hit that initiates the death scene.
    while GetGameTick()<290 do WaitTicks(1) end
    local c=import('/lua/sim/ScenarioUtilities.lua').CreateArmyUnit('ARMY_ENEM01','P1_ENEM01_UC01')
    while GetGameTick()<360 do WaitTicks(1) end
    log('CANNON '..GetGameTick()..' '..c:GetEntityId()..' '..tostring(ScenarioInfo.UnitCannon_North==c))
    local i=ScenarioInfo
    local cannon=import('/lua/sim/ScenarioFramework/ScenarioGameUtilsUnitCannon.lua')
    local original=cannon.StartCannon
    local load=cannon.AddAmmoReadyCheck
    local hits=cannon.CheckAmmoReadyForCombat
    local seen={}
    local n=0
    local landed=0
    local atTarget={}
    cannon.StartCannon=function(data)
        log('START '..GetGameTick()..' '..data.cannonUnit:GetEntityId()..' '..data.strArmyName..' '..data.shotsPerVolley..' '..data.ammoUnitType)
        return original(data)
    end
    cannon.AddAmmoReadyCheck=function(u,path)
        n=n+1
        local id=u:GetEntityId()
        seen[id]=n
        log('LOAD '..GetGameTick()..' '..n..' '..id..' '..u:GetUnitId()..' '..path)
        return load(u,path)
    end
    cannon.CheckAmmoReadyForCombat=function(arg,u,new,old)
        local id=u:GetEntityId()
        if seen[id] then
            local p=u:GetPosition()
            log(string.format('LAYER %d %d %d %s %s %.9g %.9g %.9g',GetGameTick(),seen[id],id,tostring(old),tostring(new),p[1],p[2],p[3]))
            -- Some transitions are at the muzzle. Count a tank only once
            -- and only at the receiving end of the flight.
            if new=='Land' and old=='Air' and p[3]>500 and not atTarget[id] then
                atTarget[id]=true
                landed=landed+1
            end
        end
        return hits(arg,u,new,old)
    end
    local north=i.ENEMAIR_CDR
    local east=i.ENEMLAND_CDR
    log('BEFORE '..GetGameTick()..' '..north:GetEntityId()..' '..east:GetEntityId()..' '..tostring(i.M1_obj10.Complete))
    east:SetHealth(i.PLAYER_CDR,100)
    east:OnDamage(i.PLAYER_CDR,15,Vector(0,0,0),'Normal')
    log('HIT '..GetGameTick()..' '..east:GetHealth()..' '..tostring(east:IsDead()))
    local dead=false
    while GetGameTick()<950 do
        if not dead and east:IsDead() then
            dead=true
            log('DEATH '..GetGameTick()..' '..tostring(north:IsDead()))
        end
        if landed>=10 then break end
        WaitTicks(1)
    end
    log('END '..GetGameTick()..' '..n..' '..landed..' '..tostring(i.M1_obj10.Complete))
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
