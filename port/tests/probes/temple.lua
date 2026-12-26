-- Private offline I05 capture trial. Take the Space Temple using the commander.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    if GetGameTick()<=730 then emit('SC2TEM '..s) end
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
    while GetGameTick()<125 or not i.S2_obj10 do
        if GetGameTick()>680 then log('TIMEOUT') return end
        WaitTicks(1)
    end
    local c=i.PLAYER_CDR
    local b=ArmyBrains[1]
    local temple=i.P1_ENEM01_Teleporter
    local function owner()
        local u=b:GetListOfUnits(categories.scb2502,false)[1]
        return u and u:GetEntityId() or -1
    end
    log("ORDER "..GetGameTick().." "..c:GetEntityId().." "..temple:GetEntityId().." "..temple:GetHealth().." "..tostring(i.S2_obj10.Complete))
    IssueCapture({c},temple)
    local won=false
    for j=0,720 do
        local p=c:GetPosition()
        local id=owner()
        if j%5==0 or j>=535 then
            log(string.format('STEP %d %d %.9g %.9g %.9g %d %s %.9g',GetGameTick(),j,p[1],p[2],p[3],id,tostring(i.S2_obj10.Complete),b:GetEconomyStored('RESEARCH')))
        end
        if id>0 and not won then
            log("OWN "..GetGameTick().." "..id.." "..tostring(temple:IsDead()))
            won=j
        end
        if won and j>=won+42 then break end
        WaitTicks(1)
    end
    log("END "..GetGameTick().." "..owner().." "..tostring(i.S2_obj10.Complete).." "..tostring(c:IsDead()))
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
