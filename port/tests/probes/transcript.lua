-- Private offline skirmish observation. Report changes without issuing orders.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    local function log(value)
        emit('SC2WATCH ' .. value)
    end
    local last = {}
    ForkThread(function()
        while true do
            local t = GetGameTick()
            local current = {}
            local count = 0
            for i,army in ipairs(ArmyBrains) do
                for _,u in ipairs(army:GetListOfUnits(categories.ALLUNITS,false) or {}) do
                    if not u:IsDead() then
                        local id = u:GetEntityId()
                        local p = u:GetPosition()
                        local state = string.format('%d %s %.9g %.9g %.9g %.9g %.9g %d',i,
                            u:GetBlueprint().BlueprintId,p[1],p[2],p[3],u:GetHealth(),
                            u:GetFractionComplete(),table.getn(u:GetCommandQueue() or {}))
                        current[id] = state
                        count = count+1
                        if last[id] ~= state then log(string.format('U %d %d %s',t,id,state)) end
                    end
                end
                log(string.format('E %d %d %d %.9g %.9g %.9g',t,i,army:IsDefeated() and 1 or 0,
                    army:GetEconomyStored('MASS'),army:GetEconomyStored('ENERGY'),army:GetEconomyStored('RESEARCH')))
            end
            for id,_ in pairs(last) do
                if not current[id] then log(string.format('X %d %d',t,id)) end
            end
            last = current
            log(string.format('T %d %d',t,count))
            WaitTicks(2)
        end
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
