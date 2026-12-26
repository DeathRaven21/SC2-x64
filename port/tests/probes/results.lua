-- Private offline skirmish observation. Set victory in both probes.
local victory = false
local start = BeginSession
function BeginSession()
    start()
    local rules = import('/lua/sim/victory.lua')
    local finish = rules.EndGame
    rules.EndGame = function(...)
        LOG('SC2RESULT SIMSTOP ' .. tostring(GetGameTick()))
        return finish()
    end
    ForkThread(function()
        local army = victory and 2 or 1
        local commander = assert(ArmyBrains[army]:GetListOfUnits(categories.COMMAND,false)[1])
        local destructing = false
        local lost = false
        while GetGameTick()<300 do
            local tick = GetGameTick()
            if tick == 10 and victory then
                LOG('SC2RESULT ELIMINATE ' .. tostring(tick) .. ' ' .. tostring(army))
                commander:Kill()
            end
            if not lost then
                local now = commander.SelfDestructThread and true or false
                if now ~= destructing then
                    LOG('SC2RESULT ARMED ' .. tostring(tick) .. ' ' .. tostring(now))
                    destructing = now
                end
                if commander.Dead or commander:IsDead() or ArmyBrains[army]:IsDefeated() then
                    LOG('SC2RESULT DEAD ' .. tostring(tick) .. ' ' .. tostring(army))
                    lost = true
                end
            end
            WaitTicks(1)
        end
    end)
end
