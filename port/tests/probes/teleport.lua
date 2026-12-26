-- Private I03 command sampling, using the normal simulation order and ability.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    emit('SC2WARP '..s)
end
local reset = ResetSyncTable
local replies = {}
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
    reset()
end
local function trial()
    while GetGameTick()<60 or not ScenarioInfo.S2_obj10 do
        if GetGameTick()>=530 then log('NO OBJECTIVE') return end
        WaitTicks(1)
    end
    local b=ArmyBrains[1]
    local c=ScenarioInfo.PLAYER_CDR
    log('START '..GetGameTick()..' '..c:GetUnitId()..' '..c:GetEntityId()..' '..tostring(b:HasResearched('ICB_MOVESPEED')))
    b:StartResearch('ICA_TELEPORT',1)
    WaitTicks(10)
    log('TECH '..GetGameTick()..' '..tostring(b:HasResearched('ICA_TELEPORT')))
    local function order(x,z)
        local cmd=IssueTeleport({c},Vector(x,GetSurfaceHeight(x,z),z))
        log('ORDER '..GetGameTick()..' '..x..' '..z..' '..type(cmd))
    end
    for j=0,180 do
        if j==0 then order(464,540)
        elseif j==35 or j==135 then order(427,565) end
        local p=c:GetPosition()
        log(string.format('POSE %d %d %.9g %.9g %.9g %.9g %.9g %.9g',
             GetGameTick(),j,p[1],p[2],p[3],c:GetHealth(),b:GetEconomyStored('ENERGY'),b:GetEconomyStored('RESEARCH')))
        WaitTicks(1)
    end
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
