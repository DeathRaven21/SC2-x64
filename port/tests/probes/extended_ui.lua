-- Local harness. Save to an unused private path and close once the order completes.
local output = 'SAVEFILE'
local original = OnSync
local fast,ready,saving,done = false,false,false,false
local function inspect(t)
    if not fast and t >= 25 then
        fast = true
        SetGameSpeed(10)
    end
    if t >= 17850 and not ready then
        ready = true
        SetGameSpeed(0)
    end
    if t >= 17990 then
        local u = GetUnitById(0)
        local p = u:GetPosition()
        local q = u:GetCommandQueue()
        LOG(string.format('SC2LONG VIEW %d %.9g %.9g %d',t,p[1],p[3],table.getn(q)))
    end
    if t >= 18000 and not saving then
        saving = true
        LOG('SC2LONG REQUEST ' .. tostring(t))
        assert(string.find(output,'%.SC2SkirmishSaveGame'Thirty minute save',function(ok,reason)
            LOG('SC2LONG SAVED ' .. tostring(ok) .. ' ' .. tostring(reason))
        end)
    end
end
function OnSync()
    original()
    if done then return end
    local t = GameTick()
    local ok,message = pcall(inspect,t)
    if not ok then LOG('SC2LONG ERROR ' .. tostring(message)) end
    if not ok or t >= 18125 then
        LOG('SC2LONG END ' .. tostring(t))
        done = true
        ExitApplication()
    end
end
),'Choose an unused save path')
        InternalSaveGame(output,'Thirty minute save',function(ok,reason)
            LOG('SC2LONG SAVED ' .. tostring(ok) .. ' ' .. tostring(reason))
        end)
    end
end
function OnSync()
    original()
    if done then return end
    local t = GameTick()
    local ok,message = pcall(inspect,t)
    if not ok then LOG('SC2LONG ERROR ' .. tostring(message)) end
    if not ok or t >= 18125 then
        LOG('SC2LONG END ' .. tostring(t))
        done = true
        ExitApplication()
    end
end
