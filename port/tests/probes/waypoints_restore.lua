-- Observe both engines without adding orders to a restored queue.
local function observe(emit,stop)
    local last = -1
    local function state()
        if GetGameTick() == last then return end
        last = GetGameTick()
        local u = GetEntityById(0)
        local q,p = u:GetDetailedCommandQueue(),u:GetPosition()
        local function describe(order)
            if not order then return '- 0 0' end
            local dst = order.position
            return string.format('%s %.9g %.9g',order.type,dst[1],dst[3])
        end
        emit(string.format('SC2MOVE RESTORE %d %.9g %.9g %d %s %s',GetGameTick(),
            p[1],p[3],table.getn(q),describe(q[1]),describe(q[2])))
    end
    state()
    ForkThread(function()
        while GetGameTick() < stop do
            state()
            WaitTicks(2)
        end
        emit('SC2MOVE END ' .. tostring(GetGameTick()))
    end)
end
if SC2_TEST_LOG then
    observe(SC2_TEST_LOG,SC2_TEST_END)
else
    local previous=OnPostLoad
    function OnPostLoad()
        previous()
        LOG("SC2LAB LOAD "..tostring(GetGameTick()))
        observe(LOG,GetGameTick()==18010 and 18110 or 490)
    end
end
