-- Private offline skirmish observation. Finish the command thread before saving.
local function post()
    ForkThread(function()
        while GetGameTick() < 15 do WaitTicks(2) end
        local unit = GetEntityById(0)
        local function point(x,z) return {x,GetSurfaceHeight(x,z),z} end
        IssueMove({unit},point(701.5,345.5))
        IssueMove({unit},point(701.5,377.5))
        while GetGameTick() < 42 do WaitTicks(2) end
        local q = unit:GetDetailedCommandQueue()
        local a,b = q[1].position,q[2].position
        LOG(string.format('SC2MOVE ORDERS %d %s %.9g %.9g %s %.9g %.9g',
            GetGameTick(),q[1].type,a[1],a[3],q[2].type,b[1],b[3]))
    end)
end
local start = BeginSession
function BeginSession()
    start()
    post()
end
