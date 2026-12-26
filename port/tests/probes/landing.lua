-- Private offline skirmish observation. Follow the first I02 wave.
local emit = SC2_TEST_LOG or LOG
local function log(s)
    emit("SC2LAND "..s)
end

local roster = {}
local started, completed, second, awarded
local count = 0
local reset = ResetSyncTable
function ResetSyncTable()
    local t, info = GetGameTick(), ScenarioInfo
    if not started and info and info.P1_ObjectiveUnits and info.M1_obj10 then
        started = t
        log("START "..t.." "..info.PartNumber)
        for _, unit in info.P1_ObjectiveUnits do
            local item = { unit = unit, id = unit:GetEntityId() }
            table.insert(roster, item)
            log("UNIT "..item.id.." "..unit:GetBlueprint().BlueprintId)
        end
    end
    if started and not awarded then
        for _, row in ipairs(roster) do
            if not row.dead and row.unit:IsDead() then
                row.dead = true
                count = count + 1
                log("LOSS "..t.." "..row.id)
            end
        end
        if not completed and info.M1_obj10.Complete then
            completed = t
            log("DONE "..t.." "..count)
        end
        if not second and info.PartNumber == 2 then
            second = t
            log("SECOND "..t.." "..table.getn(info.P2_ObjectiveUnits).." "..info.AssaultBlock:GetUnitId())
        end
        if Sync and Sync.ObjectivesUpdateTable then
            for _,item in ipairs(Sync.ObjectivesUpdateTable) do
                if item.tag == "Objective0" and (item.updateField == "progress" or item.updateField == "complete") then
                    log("GOAL "..t.." "..item.updateField.." "..tostring(item.updateData))
                end
            end
        end
        if completed and t >= completed + 68 then
            log("RESEARCH "..t.." "..string.format("%.9g",ArmyBrains[1]:GetEconomyStored('RESEARCH')))
            if t >= completed + 75 then awarded = true end
        end
    end
    reset()
end
