-- Private offline skirmish observation. Starting army totals.
local start = BeginSession
function BeginSession()
    start()
    ForkThread(function()
        while GetGameTick() < 10 do WaitTicks(2) end
        LOG(string.format('SC2GROUP CAP %d %d %d',GetGameTick(),GetArmyUnitCostTotal(1),GetArmyUnitCap(1)))
        local function untilTick(t)
            while GetGameTick() < t do WaitTicks(2) end
        end
        local function point(x,z) return {x,GetSurfaceHeight(x,z),z} end
        untilTick(55)
        local crew = {GetEntityById(1),GetEntityById(2)}
        IssueFormAggressiveMove(crew,point(677.5,345.5),'AttackFormation',0)
        IssueFormAggressiveMove(crew,point(677.5,352.5),'AttackFormation',0)
        IssueFormMove(crew,point(663.5,352.5),'AttackFormation',0)
        untilTick(57)
        for _,u in ipairs(crew) do
            local queue = u:GetDetailedCommandQueue()
            for i,q in ipairs(queue) do
                LOG(string.format('SC2GROUP ROUTE %d %d %s %.9g %.9g',u:GetEntityId(),i,q.type,q.position[1],q.position[3]))
            end
        end
        untilTick(103)
        local tank = assert(CreateUnit('uul0101',1,680,GetTerrainHeight(680,325),325))
        LOG('SC2GROUP SPAWN ' .. tostring(tank:GetEntityId()))
        untilTick(140)
        IssueMove({tank},point(688,323))
    end)
end
