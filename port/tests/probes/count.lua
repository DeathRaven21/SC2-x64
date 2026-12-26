-- Private offline skirmish observation. Exercise the stock countdown callback.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    ForkThread(function()
        local toggle = import('/lua/sim/selfdestruct.lua').ToggleSelfDestruct
        local commander = GetEntityById(0)
        local army = ArmyBrains[1]
        local id = commander:GetEntityId()
        while true do
            local t = GetGameTick()
            if t == 10 or t == 28 or t == 38 then
                toggle({units={id},owner=army:GetArmyIndex()})
            end
            local live = not commander:BeenDestroyed() and not commander:IsDead()
            emit(string.format('SC2COUNT T %d %d %d %d %.9g',t,
                live and 1 or 0,live and commander.SelfDestructThread and 1 or 0,
                army:IsDefeated() and 1 or 0,live and commander:GetHealth() or -1))
            if t >= 108 then break end
            WaitTicks(2)
        end
        emit('SC2COUNT END ' .. tostring(GetGameTick()))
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
