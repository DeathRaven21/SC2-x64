-- Private offline skirmish observation. One order before the 30 minute mark.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    ForkThread(function()
        local acu = GetEntityById(0)
        for i=1,18 do
            local target = i == 18 and 17990 or i*1000
            while GetGameTick() < target do WaitTicks(2) end
            local living,busy = 0,0
            for _,brain in ipairs(ArmyBrains) do
                local units = brain:GetListOfUnits(categories.ALLUNITS,false) or {}
                for _,unit in pairs(units) do
                    if not unit:IsDead() then
                        living = living+1
                        if table.getn(unit:GetDetailedCommandQueue()) > 0 then busy = busy+1 end
                    end
                end
            end
            local p = acu:GetPosition()
            emit(string.format('SC2LONG SAMPLE %d %d %d %d %.9g %.9g',
                GetGameTick(),table.getn(ArmyBrains),living,busy,p[1],p[3]))
        end
        local p = acu:GetPosition()
        IssueMove({acu},{p[1]+12,GetSurfaceHeight(p[1]+12,p[3]),p[3]})
        WaitTicks(2)
        local front = acu:GetDetailedCommandQueue()[1]
        emit(string.format('SC2LONG ORDER %d %s %.9g %.9g',GetGameTick(),front.type,
            front.position[1],front.position[3]))
    end)
end
if SC2_TEST_LOG then
    observe()
else
    local start = BeginSession
    function BeginSession()
        start()
        BeginSession = start
        observe()
    end
end
