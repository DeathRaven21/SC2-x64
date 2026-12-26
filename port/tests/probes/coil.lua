-- Offline C06 trial. Exercise the coils, Gauge's protection and the victory sequence.
local onPC = not SC2_TEST_LOG
local emit = SC2_TEST_LOG or LOG
local function log(s)
    if GetGameTick()<=2300 then emit('SC2COIL '..s) end
end
-- Movie playback can run on a different clock from the simulation.
-- Observe real notifications and the game tick when each is consumed.
-- Only the native runner can supply a recorded schedule. Leave a real
-- notification pending until that tick. Never synthesize completion.
local ticks = SC2_TEST_LOG and SC2_FILM_TICKS
local finished = UIAreMoviesFinished
local playing = 0
function UIAreMoviesFinished()
    if ticks and ticks[playing] and GetGameTick()<ticks[playing] then return false end
    local done = finished()
    if done then log("FINISH "..GetGameTick().." "..playing) end
    return done
end

local replies = {}
local reset = ResetSyncTable
function ResetSyncTable()
    local t = GetGameTick()
    if Sync and Sync.PlayMovies then
        playing=playing+1
        log('FILM '..t..' '..playing..' '..Sync.PlayMovies)
    end
    if Sync and Sync.OperationComplete then
        local result=Sync.OperationComplete
        local summary=result.ScoreSummary
        log("SCORE "..t.." "..summary.CombatPoints.." "..summary.ResearchPoints.." "..summary.TimePoints
            .." "..summary.ObjectivesPoints.." "..summary.OverallPoints.." "..summary.OverallMedals
            .." "..summary.CombatStars.." "..summary.ResearchStars.." "..summary.TimeStars.." "..summary.ObjectivesStars)
        log('RESULT '..t..' '..tostring(result.opKey)..' '..tostring(result.difficulty)..' '..tostring(result.success)
            ..' '..tostring(result.allPrimary)..' '..tostring(result.allSecondary))
    end
    if onPC and Sync and Sync.SetSelection then
        for _,id in pairs(Sync.SetSelection) do
            local u=GetEntityById(id)
            emit('SC2POD SIM '..t..' '..tostring(id)..' '..tostring(u and u:GetArmy()))
        end
    end
    if Sync and Sync.PlayMFDMovie then
        local id = Sync.PlayMFDMovie.ID
        log('MOVIE '..t..' '..id)
        -- Keep Gauge alive during the second camera movement. The first
        -- line of the victory scene has a 7.7 second duration.
        local delay = id=='DIALOG_ID_29' and 77 or 6
        replies[t+delay] = id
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
    local b=ArmyBrains[1]
    while GetGameTick()<190 do WaitTicks(1) end
    local coils=i.ArtifactPowerCoils
    local gauge=i.GAUGE_CDR
    local function strike(k)
        local u=coils[k]
        log('HIT '..GetGameTick()..' '..k..' '..u:GetEntityId()..' '..u:GetUnitId())
        u:SetHealth(i.PLAYER_CDR,100)
        u:OnDamage(i.PLAYER_CDR,15,Vector(0,0,0),'Normal')
    end
    local function flag(v)
        if v then return '1' end
        return '0'
    end
    local last=''
    while GetGameTick()<=1310 do
        local t=GetGameTick()
        if t==250 then strike(1)
        elseif t==475 then strike(2)
        elseif t==675 then strike(3)
        elseif t==875 then strike(4) end
        if t==220 or t==790 or t==1210 then
            local before=gauge:GetHealth()
            gauge:OnDamage(i.PLAYER_CDR,250,Vector(0,0,0),'Normal')
            log(string.format('GAUGE %d %.9g %.9g',t,before,gauge:GetHealth()))
        end
        local state=''
        for k=1,4 do state=state..flag(coils[k]:IsDead()) end
        state=state..flag(i.S1_obj10 and i.S1_obj10.Complete)..flag(i.P1_GaugeProtectedUnits_Table)
        if state~=last or t%10==0 then
            log(string.format('STEP %d %s %.9g %.9g',t,state,gauge:GetHealth(),b:GetEconomyStored('RESEARCH')))
            last=state
        end
        WaitTicks(1)
    end
    log('END '..GetGameTick()..' '..last)
    WaitTicks(5)
    log('STRIKE '..GetGameTick()..' '..gauge:GetEntityId()..' '..gauge:GetUnitId())
    gauge:SetHealth(i.PLAYER_CDR,100)
    gauge:OnDamage(i.PLAYER_CDR,15,Vector(0,0,0),'Normal')
    local changed=''
    while GetGameTick()<2250 do
        local state=flag(i.VictoryStarted)..flag(gauge:IsDead())..flag(i.M1_obj10 and i.M1_obj10.Complete)
        state=state..flag(i.H2_obj10 and i.H2_obj10.Complete)..flag(i.OpEnded)..flag(i.OpVictorious)
        local t=GetGameTick()
        if state~=changed or t%25==0 then
            log('ENDING '..t..' '..state..' '..flag(i.PLAYER_CDR:IsDead()))
            changed=state
        end
        if i.OpEnded then break end
        WaitTicks(1)
    end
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
