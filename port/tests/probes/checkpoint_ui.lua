-- Local harness. Observe one restored PC campaign and its objective changes.
local old=OnSync
local first
local done=false
local function value(s) return tostring(s or "") end
function OnSync()
    local tick=GameTick()
    if not first and tick>0 then
        first=tick
        LOG("SC2LAB UI "..tostring(tick))
        SetGameSpeed(10)
    end
    if not first or tick<=first+160 then
        for tag,item in pairs(Sync.ObjectivesTable or {}) do
            LOG("SC2CP ADD "..tick.." "..value(tag).."|"..value(item.type).."|"..value(item.title).."|"..value(item.progress).."|"..value(item.complete))
        end
        for _,item in ipairs(Sync.ObjectivesUpdateTable or {}) do
            if item.updateField=="progress" or item.updateField=="complete" or item.updateField=="delete" then
                LOG("SC2CP SET "..tick.." "..value(item.tag).."|"..item.updateField.."|"..value(item.updateData))
            end
        end
    end
    old()
    if not done and first and tick>=first+171 then
        done=true
        LOG("SC2LAB FINISH "..tostring(tick))
        ExitApplication()
    end
end
