-- Private offline skirmish observation. No orders or changes to game speed.
-- Pair this with the opening recorder and the single-player launch observer.
local function sampleOutcome()
    local emit = SC2_TEST_LOG or LOG
    local function note(row)
        emit('SC2LIFE ' .. row)
    end
    ForkThread(function()
        -- The existing PC trace began at 609, then sampled every nine ticks.
        local start = GetGameTick()
        if start < 609 then WaitTicks(610-start) end
        while true do
            local t = GetGameTick()
            local commander = false
            for i, army in ipairs(ArmyBrains) do
                local units = army:GetListOfUnits(categories.ALLUNITS,false) or {}
                local live,complete = 0,0
                for _,unit in ipairs(units) do
                    if not unit:IsDead() then
                        local id = unit:GetEntityId()
                        local bp = unit:GetBlueprint().BlueprintId
                        if i == 1 and bp == 'uul0001' then commander = true end
                        if i == 1 or (t-609)%90 == 0 then
                            local p = unit:GetPosition()
                            note(string.format('U %d %d %d %s %.9g %.9g %.9g %.9g %.9g %.9g',
                                t,i,id,bp,p[1],p[2],p[3],unit:GetHealth(),unit:GetMaxHealth(),unit:GetFractionComplete()))
                        end
                        live = live + 1
                        if unit:GetFractionComplete() >= 1 then complete = complete + 1 end
                    end
                end
                note(string.format('E %d %d %d %d %.9g %.9g %.9g %.9g %.9g',t,i,live,complete,
                    army:GetEconomyStored('MASS'),army:GetEconomyStored('ENERGY'),
                    army:GetEconomyStored('RESEARCH'),army:GetEconomyIncome('MASS'),
                    army:GetEconomyIncome('ENERGY')))
            end
            note(string.format('T %d',t))
            if not commander then
                note('DONE ' .. tostring(t) .. ' loss')
                break
            end
            if t >= 12000 then
                note('DONE ' .. tostring(t) .. ' limit')
                break
            end
            WaitTicks(10)
        end
    end)
end
if SC2_TEST_LOG then
    sampleOutcome()
else
    local originalBeginSession = BeginSession
    function BeginSession()
        originalBeginSession()
        sampleOutcome()
    end
end
