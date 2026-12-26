-- Private offline skirmish observation. Watch tactical meshes until they expire.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    ForkThread(function()
        local pings = import('/lua/sim/SimPing.lua')
        local animate,send = pings.AnimatePingMesh,pings.SendData
        local ids = {}
        local count = 0
        pings.AnimatePingMesh = function(entity)
            local id = entity:GetEntityId()
            ids[id] = GetGameTick()
            emit(string.format('SC2PING MESH %d %d',GetGameTick(),id))
            return animate(entity)
        end
        pings.SendData = function(data)
            send(data)
            if data.Type and not data.Action then
                count = count+1
                local p = data.Location
                emit(string.format('SC2PING DATA %d %s %s %s %d %d %.9g %.9g %.9g %s',
                    GetGameTick(),data.Type,data.ArrowColor,data.Mesh,data.Owner,data.Lifetime,
                    p[1],p[2],p[3],data.Sound))
            end
        end
        while true do
            local t = GetGameTick()
            local live = 0
            for id,born in pairs(ids) do
                local e = GetEntityById(id)
                if e and not e:BeenDestroyed() then
                    live = live+1
                else
                    emit(string.format('SC2PING GONE %d %d %d',t,id,t-born))
                    ids[id] = nil
                end
            end
            if t >= 5 then emit(string.format('SC2PING T %d %d',t,live)) end
            if t >= 170 then break end
            WaitTicks(2)
        end
        pings.AnimatePingMesh,pings.SendData = animate,send
        emit(string.format('SC2PING END %d %d',GetGameTick(),count))
    end)
end
if SC2_TEST_LOG then
    observe()
else
    local start = BeginSession
    function BeginSession()
        start()
        observe()
    end
end
