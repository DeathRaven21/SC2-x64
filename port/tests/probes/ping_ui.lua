-- Local harness. Use the active ping bindings and fixed map points.
local original = OnSync
local keys,ui
local index = 1
local function inspect(t)
    if not ui and t >= 5 then
        keys = import('/lua/keymap/keymapper.lua').GetKeyMappings(false)
        ui = import('/lua/ui/game/ping.lua')
        local display = ui.DisplayPing
        ui.DisplayPing = function(batch)
            display(batch)
            for _,p in pairs(batch) do
                if p.Type and not p.Action then
                    LOG(string.format('SC2PING DISPLAY %d %s %s %s',GameTick(),p.Type,p.ArrowColor,p.Mesh))
                end
            end
        end
    end
    if index <= 3 and t >= 20*index and SessionIsActive() then
        local n = index
        local name = 'F' .. tostring(n+4)
        local old = ui.GetMouseWorldPos
        ui.GetMouseWorldPos = function() return {660+n*5,20,349+n*4} end
        LOG(string.format('SC2PING KEY %d %s',t,name))
        ConExecute(keys[name].action)
        ui.GetMouseWorldPos = old
        index = index+1
    end
end
function OnSync()
    original()
    if index == 5 then return end
    local t = GameTick()
    local ok,message = pcall(inspect,t)
    if not ok then LOG('SC2PING ERROR ' .. tostring(message)) end
    if not ok or t >= 185 then
        LOG('SC2PING EXIT ' .. tostring(t))
        index = 5
        ExitApplication()
    end
end
