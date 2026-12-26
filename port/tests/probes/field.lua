-- Private offline skirmish observation. One move, one formation and one airlift.
local function runField()
    local emit = SC2_TEST_LOG or LOG
    local function log(value)
        emit('SC2FIELD ' .. value)
    end
    local function point(x,z)
        return {x,GetTerrainHeight(x,z),z}
    end
    local function spawn(bp,x,z)
        return assert(CreateUnit(bp,1,x,GetTerrainHeight(x,z),z))
    end
    ForkThread(function()
        local start = GetEntityById(0):GetPosition()
        local plane = assert(CreateUnit('uua0901',1,start[1]-6,0,start[3]+2))
        local riders = {GetEntityById(1),GetEntityById(2)}
        local factory = spawn('uub0001',848,340)
        local squad = {}
        for i=0,5 do
            squad[i+1] = spawn('uul0101',823+4*math.floor(i/3),336+4*math.mod(i,3))
        end
        local tank = spawn('uul0101',680,325)
        local phase = 0
        local function snapshot(t,role,u)
            local p = u:GetPosition()
            local queue = u:GetDetailedCommandQueue()
            log(string.format('U %d %s %d %s %.9g %.9g %.9g %d %s %d %d',t,role,u:GetEntityId(),u:GetBlueprint().BlueprintId,
                p[1],p[2],p[3],table.getn(queue),queue[1] and queue[1].type or '-',
                u:IsUnitState('Moving') and 1 or 0,u ~= plane and u:GetParent() == plane and 1 or 0))
        end
        while true do
            local t = GetGameTick()
            if t == 11 then
                IssueTransportLoad(riders,plane)
                phase = 1
            end
            if t == 20 then
                IssueFormMove(squad,point(871,340),'AttackFormation',0)
                IssueMove({tank},point(764,325))
            end
            if t == 65 then
                IssueClearCommands({tank})
                IssueStop({tank})
            end
            if phase == 1 and riders[1]:GetParent() == plane and riders[2]:GetParent() == plane then
                IssueTransportUnload({plane},point(846,426))
                phase = 2
            elseif phase == 2 and riders[1]:GetParent() ~= plane and riders[2]:GetParent() ~= plane
                    and table.getn(plane:GetCommandQueue()) == 0 then
                for i,u in ipairs(riders) do
                    local p = u:GetPosition()
                    IssueMove({u},point(p[1],p[3]+(i == 1 and -9 or 9)))
                end
                phase = 3
            end
            local pos = plane:GetPosition()
            log(string.format('T %d %d %.9g',t,phase,GetSurfaceHeight(pos[1],pos[3])-GetTerrainHeight(pos[1],pos[3])))
            snapshot(t,'tank',tank)
            snapshot(t,'base',factory)
            for i,u in ipairs(squad) do snapshot(t,'f' .. i,u) end
            snapshot(t,'plane',plane)
            for i,u in ipairs(riders) do snapshot(t,'r' .. i,u) end
            if t >= 420 then break end
            WaitTicks(2)
        end
        log('END ' .. tostring(GetGameTick()))
    end)
end
if SC2_TEST_LOG then
    runField()
else
    local originalBeginSession = BeginSession
    function BeginSession()
        originalBeginSession()
        runField()
    end
end
