-- Private offline skirmish observation. The replay supplies every input.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    ForkThread(function()
        local brain = ArmyBrains[1]
        local factory
        local repeatFlag = 0
        while true do
            local t = GetGameTick()
            local engineers,complete,upgrades,built,progress = 0,0,0,0,0
            for _,u in ipairs(brain:GetListOfUnits(categories.ALLUNITS,false) or {}) do
                local bp = u:GetBlueprint().BlueprintId
                if bp == 'uub0001' and not factory then
                    factory = u
                    local enable,disable = u.OnStartRepeatQueue,u.OnStopRepeatQueue
                    u.OnStartRepeatQueue = function(self)
                        repeatFlag = 1
                        if enable then enable(self) end
                    end
                    u.OnStopRepeatQueue = function(self)
                        repeatFlag = 0
                        if disable then disable(self) end
                    end
                end
                if bp == 'uul0002' then
                    engineers = engineers+1
                    if not u:IsBeingBuilt() then complete = complete+1
                    else progress = u:GetFractionComplete() end
                end
                if bp == 'uum0111' then
                    upgrades = upgrades+1
                    if not u:IsBeingBuilt() then built = built+1 end
                end
            end
            local num,paused,order = 0,0,'-'
            if factory then
                num = factory:GetNumBuildOrders(categories.ALLUNITS)
                paused = factory:IsPaused() and 1 or 0
                local q = factory:GetDetailedCommandQueue()
                if q[1] then order = q[1].type end
            end
            emit(string.format('SC2QUEUE Q %d %d %.9g %d %d %d %s %d %d %.9g %d %d %.9g %.9g',t,
                factory and factory:GetEntityId() or -1,factory and factory:GetFractionComplete() or 0,
                num,paused,repeatFlag,order,engineers,complete,progress,upgrades,built,
                brain:GetEconomyStored('MASS'),brain:GetEconomyStored('ENERGY')))
            if t >= 1200 then break end
            WaitTicks(2)
        end
        emit('SC2QUEUE END ' .. tostring(GetGameTick()))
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
