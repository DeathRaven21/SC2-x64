-- Private offline I06 trial. Follow the three commander death callbacks and protect Maddox.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    if GetGameTick()<=915 then emit('SC2ALLY '..s) end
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
    while GetGameTick()<225 do WaitTicks(1) end
    local i=ScenarioInfo
    local b=ArmyBrains[1]
    local u={i.UEF_CDR,i.CYBRAN_CDR,i.ILLUM_CDR,i.ALLY01_CDR}
    local function hit(n)
        local a=u[n]
        log('HIT '..GetGameTick()..' '..n..' '..a:GetEntityId()..' '..a:GetUnitId())
        a:SetHealth(i.PLAYER_CDR,100)
        a:OnDamage(i.PLAYER_CDR,15,Vector(0,0,0),'Normal')
    end
    local function flag(v)
        if v then return '1' end
        return '0'
    end
    local last=''
    while GetGameTick()<=900 do
        local t=GetGameTick()
        if t==250 then hit(1)
        elseif t==450 then hit(2)
        elseif t==650 then hit(3) end
        local state=flag(u[1]:IsDead())..flag(u[2]:IsDead())..flag(u[3]:IsDead())..flag(u[4]:IsDead())
        local result=flag(i.M1_obj10.Complete)..flag(i.M2_obj10.Complete)..flag(i.H1_obj10 and i.H1_obj10.Complete)..flag(i.OpEnded)..flag(i.OpVictorious)
        if t%10==0 or state..result~=last then
            log(string.format('STATE %d %s %s %.9g',t,state,result,b:GetEconomyStored("RESEARCH")))
            last=state..result
        end
        WaitTicks(1)
    end
    log("END "..GetGameTick().." "..last)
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
