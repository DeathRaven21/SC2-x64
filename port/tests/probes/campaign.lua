-- Private campaign test. Install only for the requested launch.
-- Acknowledge the Continue prompt after the simulation publishes its ready beat.
local ready
local acknowledged
local transition = UIGetTransitionToGame
function UIGetTransitionToGame()
    if transition() then return true end
    if not ready then return false end
    if not acknowledged then
        LOG("SC2OP CONTINUE_BEAT "..tostring(GetGameTick()))
        acknowledged = true
    end
    return true
end
local reset = ResetSyncTable
function ResetSyncTable()
    local s = Sync
    if s and (s.LoadAllowPlayerReady or s.ObjectivesTable or s.DeactivateUI ~= nil or s.PlayMFDMovie) then
        local t = tostring(GetGameTick())
        if s.LoadAllowPlayerReady then
            ready = true
            LOG("SC2OP READY "..t)
        end
        if s.DeactivateUI ~= nil then LOG("SC2OP INACTIVE "..t.." "..tostring(s.DeactivateUI)) end
        if s.ObjectivesTable then
            for k,o in pairs(s.ObjectivesTable) do
                LOG("SC2OP GOAL "..t.." "..tostring(k).." "..tostring(o.type).." "..tostring(o.title))
            end
        end
        if s.PlayMFDMovie then LOG("SC2OP MOVIE "..t) end
    end
    local tick = GetGameTick()
    if tick == 170 or tick == 240 then
        local unit = ScenarioInfo.PLAYER_CDR
        if unit and not unit:IsDead() then
            local p = unit:GetPosition()
            LOG(string.format("SC2OP UNIT %d %d %s %.5f %.5f %.5f",tick,unit:GetEntityId(),
                unit:GetBlueprint().BlueprintId,p[1],p[2],p[3]))
        end
    end
    reset()
end
