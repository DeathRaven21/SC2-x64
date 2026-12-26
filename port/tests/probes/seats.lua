-- Private offline skirmish observation. Sample all armies at the same ticks.
-- The launch observer supplies the original seed and seat assignments.
local function sampleSeats()
    local emit = SC2_TEST_LOG or LOG
    local function note(row)
        emit('SC2SEATS ' .. row)
    end
    local options = ScenarioInfo.Options or {}
    note(string.format('SCENE %s %s %s %s %s %s',string.lower(ScenarioInfo.map or '-'),
        tostring(options.Victory),tostring(options.TeamLock),tostring(options.FogOfWar),
        tostring(options.UnitCap),tostring(options.PrebuiltUnits)))
    ForkThread(function()
        while true do
            local t = GetGameTick()
            for i,army in ipairs(ArmyBrains) do
                local units = army:GetListOfUnits(categories.ALLUNITS,false) or {}
                local live = 0
                for _,u in ipairs(units) do
                    if not u:IsDead() then
                        local p = u:GetPosition()
                        note(string.format('U %d %d %d %s %.9g %.9g %.9g %.9g %.9g %.9g',
                            t,i,u:GetEntityId(),u:GetBlueprint().BlueprintId,
                            p[1],p[2],p[3],u:GetHealth(),u:GetMaxHealth(),u:GetFractionComplete()))
                        live = live + 1
                    end
                end
                note(string.format('E %d %d %d %.9g %.9g %.9g %.9g %.9g',t,i,live,
                    army:GetEconomyStored('MASS'),army:GetEconomyStored('ENERGY'),
                    army:GetEconomyStored('RESEARCH'),army:GetEconomyIncome('MASS'),
                    army:GetEconomyIncome('ENERGY')))
            end
            note('T ' .. tostring(t))
            if t >= 600 then break end
            if t < 30 then WaitTicks(31-t) else WaitTicks(31) end
        end
        note('END ' .. tostring(GetGameTick()))
    end)
end
if SC2_TEST_LOG then
    sampleSeats()
else
    local originalBeginSession = BeginSession
    function BeginSession()
        originalBeginSession()
        sampleSeats()
    end
end
