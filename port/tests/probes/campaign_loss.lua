-- Fail Prime Target by losing the commander after control has returned.
local start = BeginSession
function BeginSession()
    start()
    ForkThread(function()
        while GetGameTick() < 80 do WaitTicks(1) end
        local unit = assert(ScenarioInfo.PLAYER_CDR)
        LOG("SC2LOSS KILL "..GetGameTick().." "..unit:GetEntityId())
        unit:Kill()
    end)
end

local previousReset = ResetSyncTable
local ended = false
function ResetSyncTable()
    if ScenarioInfo and ScenarioInfo.OpEnded and not ended then
        ended = true
        LOG("SC2LOSS ENDED "..GetGameTick().." "..tostring(ScenarioInfo.OpVictorious))
    end
    local result = Sync and Sync.OperationComplete
    if result then
        LOG("SC2LOSS RESULT "..GetGameTick().." "..result.opKey.." "..tostring(result.campaignID).." "..result.difficulty.." "..tostring(result.success).." "..tostring(result.allPrimary).." "..tostring(result.allSecondary))
    end
    previousReset()
end
