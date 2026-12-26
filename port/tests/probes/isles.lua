-- Private offline skirmish observation. Use Weddell Isles' actual army starts.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    local function sample(t)
        for i,army in ipairs(ArmyBrains) do
            local x,z = army:GetArmyStartPos()
            for j,other in ipairs(ArmyBrains) do
                if i ~= j then
                    local ox,oz = other:GetArmyStartPos()
                    -- The skirmish evaluator passes the enemy start first.
                    local amphibious = SourceAndDestPathableAmphibious(ox,oz,x,z)
                    local land = SourceAndDestPathableLand(ox,oz,x,z)
                    emit(string.format('SC2ISLES P %d %d %d %.9g %.9g %.9g %.9g %d %d',
                        t,i,j,x,z,ox,oz,land and 1 or 0,amphibious and 1 or 0))
                end
            end
        end
    end
    ForkThread(function()
        while true do
            local t = GetGameTick()
            if t == 1 or t == 15 or t == 30 then sample(t) end
            if t >= 30 then break end
            WaitTicks(2)
        end
        emit('SC2ISLES END ' .. tostring(GetGameTick()))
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
