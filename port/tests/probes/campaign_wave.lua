-- Prime Target on normal difficulty, seed 1234. Append after campaign.lua.
-- Set SC2_WAVE_TICK to 40 for the short route without Survivor.
local orderTick = SC2_WAVE_TICK or 41
local emit = SC2_TEST_LOG or LOG
local function log(msg)
    emit("SC2WAVE "..msg)
end
local researchOpen, invasion, firstKill
-- Selection order from the rendered land command. At the second order
-- remove dead units on each engine independently.
local ids = {37,40,34,33,38,45,36,35,39,41,42,44,43,46,47,48,7,8,9,11,12,
             13,14,15,17,21,20,23,18,19,22,26,24,25,27,28,31,30,29,32}
local function send(x,y,z)
    local group = {}
    for _,id in ipairs(ids) do
        local unit = GetUnitById(id)
        if unit and not unit:IsDead() and unit:GetArmy() == ScenarioInfo.PLAYER_CDR:GetArmy() then
            table.insert(group,unit)
        else
            log("ABSENT "..GetGameTick().." "..id)
        end
    end
    log(string.format("SEND %d %d %.9g %.9g %.9g",GetGameTick(),table.getn(group),x,y,z))
    for _,u in ipairs(group) do
        log("UNIT "..GetGameTick().." "..u:GetEntityId().." "..u:GetBlueprint().BlueprintId)
    end
    IssueClearCommands(group)
    IssueMove(group,Vector(x,y,z))
end
local function controls()
    while GetGameTick() < orderTick do WaitTicks(1) end
    local unit = assert(ScenarioInfo.PLAYER_CDR)
    local goal = Vector(538.477783,110.03125,507.495361)
    log(string.format("ORDER %d %d %.9g %.9g %.9g",GetGameTick(),unit:GetEntityId(),goal[1],goal[2],goal[3]))
    IssueMove({unit},goal)
    if orderTick == 40 then return end
    while not researchOpen or GetGameTick() < researchOpen + 40 do WaitTicks(1) end
    local buyTick = GetGameTick()
    local brain = ArmyBrains[1]
    log("BUY "..GetGameTick().." "..tostring(brain:GetEconomyStored('RESEARCH')))
    brain:StartResearch("ULB_RANGE",1)
    brain:StartResearch("ULU_ARTILLERY",1)
    while GetGameTick() < buyTick + 35 do WaitTicks(1) end
    log("RESEARCH "..GetGameTick().." "..tostring(brain:HasResearched("ULB_RANGE"))..
        " "..tostring(brain:HasResearched("ULU_ARTILLERY")))
    while not invasion or GetGameTick() < invasion + 45 do WaitTicks(1) end
    send(572.974731,110.023438,477.940582)
    while not firstKill or GetGameTick() < firstKill + 1 do WaitTicks(1) end
    send(600.038574,114.427925,478.107971)
end
if SC2_TEST_LOG then
    ForkThread(controls)
else
    local begin = BeginSession
    function BeginSession()
        begin()
        ForkThread(controls)
    end
end
local resetWave = ResetSyncTable
local survivor = true
local doneMovie = {}
function ResetSyncTable()
    local t = GetGameTick()
    if not researchOpen and ScenarioInfo and ScenarioInfo.S1_obj10 then
        researchOpen = t
        log("RESEARCH_OPEN "..t)
    end
    if not invasion and ScenarioInfo and ScenarioInfo.M2_obj10 then
        invasion = t
        log("INVASION "..t)
    end
    local m = Sync and Sync.PlayMFDMovie
    if m then log("PLAY "..t.." "..m.ID.." "..string.format("%.5f",m.duration).." "..m.movie) end
    if ScenarioInfo and ScenarioInfo.DialogueFinished then
        for name,finished in pairs(ScenarioInfo.DialogueFinished) do
            if finished and not doneMovie[name] then
                doneMovie[name] = true
                log("FINISHED "..t.." "..name)
            end
        end
    end
    if ScenarioInfo and ScenarioInfo.HiddenObjectiveSuccess == false and survivor then
        survivor = false
        log("LOSS "..t)
    end
    if Sync and Sync.ObjectivesUpdateTable then
        for _,item in ipairs(Sync.ObjectivesUpdateTable) do
            if item.updateField == "progress" or item.updateField == "complete" then
                if item.tag == "Objective4" and item.updateData == "(1/2)" then firstKill = t end
                log("UPDATE "..t.." "..item.tag.." "..item.updateField.." "..tostring(item.updateData))
            end
        end
    end
    if t == 40 or t == 41 or t == 42 or t == 50 or t == 83 then
        local unit = ScenarioInfo.PLAYER_CDR
        local q,p = unit:GetDetailedCommandQueue(),unit:GetPosition()
        log(string.format("POS %d %.9g %.9g %.9g %d",t,p[1],p[2],p[3],table.getn(q)))
    end
    local result = Sync and Sync.OperationComplete
    if result then
        log("RESULT "..t.." "..result.opKey.." "..tostring(result.campaignID).." "..
            result.difficulty.." "..tostring(result.success).." "..tostring(result.allPrimary)..
            " "..tostring(result.allSecondary))
        for k,v in pairs(result) do
            if type(v) == "number" then log("STAT "..t.." "..tostring(k).." "..tostring(v)) end
        end
    end
    resetWave()
end
