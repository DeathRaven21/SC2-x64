-- Private offline skirmish observation. Compare a live start with a PC save at 124.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    ForkThread(function()
        while GetGameTick() < 125 do WaitTicks(2) end
        local commander = GetEntityById(0)
        local opponent = GetEntityById(1048576)
        local goal = opponent:GetPosition()
        emit(string.format('SC2RESUME ORDER %d %.9g %.9g %.9g',GetGameTick(),goal[1],goal[2],goal[3]))
        IssueAggressiveMove({commander},goal)
        local health = {}
        while true do
            local t = GetGameTick()
            local p = commander:GetPosition()
            local q = commander:GetDetailedCommandQueue()
            local other = ArmyBrains[2]
            local count = 0
            for _,u in ipairs(other:GetListOfUnits(categories.ALLUNITS,false) or {}) do
                local id,hp = u:GetEntityId(),u:GetHealth()
                local prev = health[id]
                if prev and hp < prev then
                    emit(string.format('SC2RESUME HIT %d %d %.9g %.9g',t,id,prev,hp))
                end
                health[id] = hp
                count = count+1
            end
            emit(string.format('SC2RESUME T %d %.9g %.9g %.9g %s %d %.9g %.9g %.9g %.9g',t,
                p[1],p[2],p[3],q[1] and q[1].type or '-',count,commander:GetHealth(),
                other:GetEconomyStored('MASS'),other:GetEconomyStored('ENERGY'),
                other:GetEconomyStored('RESEARCH')))
            if t >= 1780 then break end
            WaitTicks(2)
        end
        emit('SC2RESUME END ' .. tostring(GetGameTick()))
    end)
end
if SC2_TEST_LOG then
    observe()
else
    local load = OnPostLoad
    function OnPostLoad()
        load()
        LOG("SC2LAB LOAD "..tostring(GetGameTick()))
        observe()
    end
    local start = BeginSession
    function BeginSession()
        start()
        observe()
    end
end
