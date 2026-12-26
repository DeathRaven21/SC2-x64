-- Local harness. Check range filters and query the live renderer console.
local original = OnSync
local mapping,prefs,listener
local index = 1
local commands = {'Alt-L','Alt-L','Ctrl-Y','Ctrl-Y','Ctrl-W','Ctrl-I',
                  'Ctrl-U','Ctrl-U','Ctrl-W','Ctrl-I','Ctrl-O','Ctrl-O'}
local current = 0
local events = {}
local function flag(v)
    return v and 1 or 0
end
local function state()
    LOG(string.format('SC2ICON RANGES %d %d %d %d',current,
        flag(prefs.GetOption('allmilitary')),flag(prefs.GetOption('allintel')),flag(prefs.GetOption('strategic_overlay'))))
    ConExecute('ui_RenderUnitBars show')
    ConExecute('ui_AlwaysRenderStrategicIcons show')
    ConExecute('ren_ui show')
end
local function inspect(t)
    if t < 8 then return end
    if not mapping then
        prefs = import('/lua/user/prefs.lua')
        mapping = import('/lua/keymap/keymapper.lua').GetKeyMappings(false)
        listener = AddConsoleOutputReciever(function(text)
            if string.find(string.lower(text),'renderunitbars') or
               string.find(string.lower(text),'renderstrategicicons') or
               string.find(string.lower(text),'ren_ui') then
                table.insert(events,'SC2ICON RENDER ' .. tostring(current) .. ' ' .. text)
            end
        end)
        SelectUnits({GetUnitById(0)})
        state()
        return
    end
    if index <= table.getn(commands) and t >= 11+index*4 then
        local key = commands[index]
        current = index
        LOG(string.format('SC2ICON KEY %d %s %s',current,key,mapping[key].action))
        ConExecute(mapping[key].action)
        state()
        index = index+1
    end
end
function OnSync()
    original()
    if index == 0 then return end
    local t = GameTick()
    local ok,message = pcall(inspect,t)
    if not ok then LOG('SC2ICON ERROR ' .. tostring(message)) end
    if not ok or t >= 80 then
        index = 0
        if listener then RemoveConsoleOutputReciever(listener) end
        for _,line in ipairs(events) do LOG(line) end
        LOG('SC2ICON END ' .. tostring(current))
        ExitApplication()
    end
end
