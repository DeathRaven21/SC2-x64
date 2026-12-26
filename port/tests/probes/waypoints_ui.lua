-- Local harness. Use an unused path in the isolated PC profile for SAVEFILE.
local output = 'SAVEFILE'
local original = OnSync
local issued = false
local done,speed = false,false
local function report(t)
    if t < 40 then return end
    local u = GetUnitById(0)
    local q,p = u:GetCommandQueue(),u:GetPosition()
    local function describe(order)
        if not order then return '- 0 0' end
        local dst = order.position
        return string.format('%s %.9g %.9g',order.type,dst[1],dst[3])
    end
    LOG(string.format('SC2MOVE VIEW %d %.9g %.9g %d %s %s',t,p[1],p[3],
        table.getn(q),describe(q[1]),describe(q[2])))
    if t >= 80 and not issued then
        issued = true
        LOG('SC2MOVE REQUEST ' .. tostring(t))
        assert(string.find(output,'%.SC2SkirmishSaveGame'Two live waypoints',function(ok,reason)
            LOG('SC2MOVE SAVED ' .. tostring(ok) .. ' ' .. tostring(reason))
        end)
    end
    if t >= 140 and not speed then speed = true SetGameSpeed(10) end
end
function OnSync()
    original()
    if done then return end
    local t = GameTick()
    local ok,message = pcall(report,t)
    if not ok then LOG('SC2MOVE ERROR ' .. tostring(message)) end
    if not ok or t >= 490 then
        LOG('SC2MOVE END ' .. tostring(t))
        done = true
        ExitApplication()
    end
end
),'Choose an unused save path')
        InternalSaveGame(output,'Two live waypoints',function(ok,reason)
            LOG('SC2MOVE SAVED ' .. tostring(ok) .. ' ' .. tostring(reason))
        end)
    end
    if t >= 140 and not speed then speed = true SetGameSpeed(10) end
end
function OnSync()
    original()
    if done then return end
    local t = GameTick()
    local ok,message = pcall(report,t)
    if not ok then LOG('SC2MOVE ERROR ' .. tostring(message)) end
    if not ok or t >= 490 then
        LOG('SC2MOVE END ' .. tostring(t))
        done = true
        ExitApplication()
    end
end
