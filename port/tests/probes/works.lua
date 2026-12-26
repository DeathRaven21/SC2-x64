-- Private offline skirmish observation. Build on two sites and rally a tank.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    local function point(x,z)
        return {x,GetTerrainHeight(x,z),z}
    end
    local function unitInfo(unit)
        if not unit then return '-1 0 0 0 0 - 0' end
        local p = unit:GetPosition()
        local q = unit:GetDetailedCommandQueue()
        return string.format('%d %.9g %.9g %.9g %.9g %s %d',unit:GetEntityId(),unit:GetFractionComplete(),
            p[1],p[2],p[3],q[1] and q[1].type or '-',unit:IsUnitState('Building') and 1 or 0)
    end
    ForkThread(function()
        local brain = ArmyBrains[1]
        local commander,engineer = GetEntityById(0),GetEntityById(1)
        local pad,site,rally = point(680,332),point(656,332),point(718,337)
        local factory,power,tank,ordered
        while true do
            local t = GetGameTick()
            if t == 10 then
                local blocked = point(682,346)
                emit('SC2WORK BLOCKED ' .. tostring(brain:CanBuildStructureAt('uub0001',blocked)))
                IssueBuildMobile({commander},blocked,'uub0001',{})
            end
            if t == 20 then
                IssueBuildMobile({commander},pad,'uub0001',{})
                IssueBuildMobile({engineer},site,'uub0702',{})
            end
            if not tank then
                for _,u in ipairs(brain:GetListOfUnits(categories.ALLUNITS,false) or {}) do
                    local bp = u:GetBlueprint().BlueprintId
                    if bp == 'uub0001' then factory = u end
                    if bp == 'uub0702' then power = u end
                    if bp == 'uul0101' then tank = u end
                end
            end
            if not ordered and factory and not factory:IsBeingBuilt() then
                IssueFactoryRallyPoint({factory},rally)
                IssueBuildFactory({factory},'uul0101',1)
                ordered = t
            end
            local dest = factory and factory:GetRallyPoint() or {0,0,0}
            emit(string.format('SC2WORK W %d %d %d %.9g %.9g %.9g %.9g %d %s %s %s %s %s',
                t,brain:CanBuildStructureAt('uub0001',pad) and 1 or 0,brain:CanBuildStructureAt('uub0702',site) and 1 or 0,
                brain:GetEconomyStored('MASS'),brain:GetEconomyStored('ENERGY'),dest[1],dest[3],ordered or 0,
                unitInfo(commander),unitInfo(engineer),unitInfo(factory),unitInfo(power),unitInfo(tank)))
            if t >= 900 then break end
            WaitTicks(2)
        end
        emit('SC2WORK END ' .. tostring(GetGameTick()))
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
