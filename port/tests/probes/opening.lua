-- Private offline skirmish observation. No orders, random calls or UI automation.
-- The same source runs in the original simulation and the x64 runner.
local function sampleOpening()
    local emit = SC2_TEST_LOG or LOG
    local function message(value)
        emit('SC2PAIR ' .. value)
    end
    local function number(value)
        if type(value) == 'number' then return string.format('%.6f',value) end
        return '-'
    end
    local function options(key)
        return tostring((ScenarioInfo.Options or {})[key] or '-')
    end
    local states = {'Moving','Building','Attacking','Upgrading','Reclaiming','Guarding','Patrolling','Busy'}
    local function flags(u)
        local value = ''
        for i, state in ipairs(states) do
            if u:IsUnitState(state) then value = value .. string.sub(state,1,2) end
        end
        if value == '' then return '.' end
        return value
    end
    message(string.format('SCENE %s %s %s %s %s %s', string.lower(ScenarioInfo.map or '-'), options('Victory'), options('TeamLock'),
            options('FogOfWar'), options('UnitCap'), options('PrebuiltUnits')))
    ForkThread(function()
        while true do
            local t = GetGameTick()
            for i, army in ipairs(ArmyBrains) do
                local units = army:GetListOfUnits(categories.ALLUNITS,false) or {}
                local live = 0
                for _, unit in ipairs(units) do
                    if not unit:IsDead() then
                        local p = unit:GetPosition()
                        message(string.format('U %d %d %d %s %s %s %s %s %s %s %s', t, i, unit:GetEntityId(),
                                unit:GetBlueprint().BlueprintId, number(p[1]), number(p[2]), number(p[3]),
                                number(unit:GetHealth()), number(unit:GetMaxHealth()), number(unit:GetFractionComplete()), flags(unit)))
                        live = live + 1
                    end
                end
                message(string.format('E %d %d %d %s %s %s %s %s', t, i, live,
                        number(army:GetEconomyStored('MASS')), number(army:GetEconomyStored('ENERGY')),
                        number(army:GetEconomyStored('RESEARCH')), number(army:GetEconomyIncome('MASS')),
                        number(army:GetEconomyIncome('ENERGY'))))
            end
            message(string.format('T %d',t))
            if t >= 1000 then break end
            if t < 90 then WaitTicks(2) else WaitTicks(10) end
        end
        message(string.format('END %d',GetGameTick()))
    end)
    -- Observe the same simulation from a second task without touching
    -- the SC2PAIR cadence or any unit command. Nine significant digits
    -- retain float precision in small motion and orientation components.
    local function motion(row)
        emit('SC2MOTION ' .. row)
    end
    local function entityId(u)
        if u and not u:IsDead() then return u:GetEntityId() end
        return -1
    end
    local function observeUnit(t,u)
        local id = u:GetEntityId()
        local bp = u:GetBlueprint().BlueprintId
        local p = u:GetPosition()
        local q = u:GetOrientation()
        local vx,vy,vz = u:GetVelocity()
        local guard = u:GetGuardedUnit()
        motion(string.format('P %d %d %s %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %d %s',
            t,id,bp,p[1],p[2],p[3],vx,vy,vz,q[1],q[2],q[3],q[4],entityId(guard),flags(u)))
        if u.BotSpawnPoints then
            for k,bone in ipairs(u.BotSpawnPoints) do
                local b = u:GetPosition(bone)
                local drone = u.BuildBots and u.BuildBots[k]
                motion(string.format('B %d %d %d %d %d %.9g %.9g %.9g',
                    t,id,k,entityId(drone),entityId(u.unitBeingBuilt),b[1],b[2],b[3]))
            end
        end
    end
    ForkThread(function()
        while true do
            local t = GetGameTick()
            if t == 609 then
                for i, army in ipairs(ArmyBrains) do
                    local live = 0
                    local units = army:GetListOfUnits(categories.ALLUNITS,false) or {}
                    for _,unit in ipairs(units) do
                        if not unit:IsDead() then
                            local p = unit:GetPosition()
                            motion(string.format('U %d %d %d %s %s %s %s %s %s %s %s',t,i,unit:GetEntityId(),
                                unit:GetBlueprint().BlueprintId,number(p[1]),number(p[2]),number(p[3]),
                                number(unit:GetHealth()),number(unit:GetMaxHealth()),number(unit:GetFractionComplete()),flags(unit)))
                            live = live + 1
                        end
                    end
                    motion(string.format('E %d %d %d %s %s %s %s %s',t,i,live,
                        number(army:GetEconomyStored('MASS')), number(army:GetEconomyStored('ENERGY')),
                        number(army:GetEconomyStored('RESEARCH')), number(army:GetEconomyIncome('MASS')),
                        number(army:GetEconomyIncome('ENERGY'))))
                end
                motion('T ' .. tostring(t))
            elseif (t >= 1 and t <= 170) or (t >= 880 and t <= 898) then
                local units = ArmyBrains[2]:GetListOfUnits(categories.ALLUNITS,false) or {}
                local live = 0
                for _,u in ipairs(units) do
                    if not u:IsDead() then
                        observeUnit(t,u)
                        live = live + 1
                    end
                end
                motion(string.format('T %d %d',t,live))
            end
            if t >= 898 then break end
            if t >= 170 and t < 609 then WaitTicks(610-t)
            elseif t >= 609 and t < 880 then WaitTicks(881-t)
            else WaitTicks(2) end
        end
        motion('END ' .. tostring(GetGameTick()))
    end)
end
if SC2_TEST_LOG then
    sampleOpening()
else
    local originalBeginSession = BeginSession
    function BeginSession()
        originalBeginSession()
        sampleOpening()
    end
end
