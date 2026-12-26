-- Private offline skirmish observation. Both runs use the same tank and sites.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    local function flag(v) return v and 1 or 0 end
    ForkThread(function()
        local team = ArmyBrains[1]
        local acu,worker = GetEntityById(0),GetEntityById(1)
        local tank,plant
        local site = {656,GetTerrainHeight(656,332),332}
        local beams = 0
        local attach = AttachBeamEntityToEntity
        AttachBeamEntityToEntity = function(u,b,v,c,a,fx)
            local beam = attach(u,b,v,c,a,fx)
            if u == worker and beam then beams = beams+1 end
            return beam
        end
        local function build(t)
            local ok = team:CanBuildStructureAt('uub0702',site)
            emit(string.format('SC2COMMAND SITE %d %d',t,flag(ok)))
            IssueBuildMobile({worker},site,'uub0702',{})
        end
        while true do
            local t = GetGameTick()
            if t == 10 then tank = assert(CreateUnit('uul0101',1,680,GetTerrainHeight(680,325),325)) end
            if t == 20 or t == 340 then build(t) end
            local n = 0
            for _,u in ipairs(team:GetListOfUnits(categories.ALLUNITS,false) or {}) do
                if u:GetBlueprint().BlueprintId == 'uub0702' then
                    n = n+1
                    plant = u
                end
            end
            emit(string.format('SC2COMMAND T %d %.9g %d %d %d %.9g %d %d %d %d %d %d %d %d %d %.9g %d %d',
                t,team:GetEconomyStored('RESEARCH'),flag(team:HasResearched('UCB_HEALTH')),
                flag(team:HasResearched('UCB_REGENERATION')),flag(team:HasResearched('UCA_HUNKER')),
                acu:GetMaxHealth(),flag(acu:IsAbilityActive('acu_hunker')),
                flag(acu:IsUnitAbilityState('acu_hunker','EAST_Ready')),
                flag(acu:IsUnitAbilityState('acu_hunker','EAST_Activated')),
                flag(acu:IsUnitAbilityState('acu_hunker','EAST_InCooldown')),
                acu:GetFireState(),tank and tank:GetEntityId() or -1,tank and tank:GetFireState() or -1,
                n,plant and plant:GetEntityId() or -1,plant and plant:GetFractionComplete() or 0,
                flag(worker:IsUnitState('Building')),beams))
            if t >= 2450 then break end
            WaitTicks(2)
        end
        AttachBeamEntityToEntity = attach
        emit('SC2COMMAND END ' .. tostring(GetGameTick()))
    end)
end
if SC2_TEST_LOG then
    observe()
else
    local originalBeginSession = BeginSession
    function BeginSession()
        originalBeginSession()
        observe()
    end
end
