-- Local harness. Compare the opening selection, named set and camera focus.
local original = OnSync
local mapping,selection,camera,command
local step = 1
local tankId
local function action(key)
    ConExecute(mapping[key].action)
end
local function report(name)
    local units = GetSelectedUnits() or {}
    local seen = {0,0,0}
    for _,u in pairs(units) do seen[u:GetEntityId()+1] = 1 end
    LOG(string.format('SC2GROUP SELECT %s %d %d %d %d',name,table.getn(units),seen[1],seen[2],seen[3]))
end
local function position(tag)
    LOG(string.format('SC2GROUP ASPECT %s %.9g %.9g %.9g',tag,GetFrame(0).Width(),GetFrame(0).Height(),camera:GetMaxZoom()))
    local p = camera:GetFocusPosition()
    local settings = camera:SaveSettings()
    LOG(string.format('SC2GROUP ORIENTATION %s %.9g %.9g %.9g',tag,p[2],settings.Pitch,settings.Heading))
    LOG(string.format('SC2GROUP CAMERA %s %.9g %.9g %.9g %.9g',
        tag,p[1] or p.x,p[3] or p.z,camera:GetTargetZoom(),camera:GetZoom()))
end
local function opening()
    local views = import('/lua/ui/game/worldview.lua').GetWorldViews()
    local view
    for _,v in pairs(views) do if v._cameraName == 'WorldCamera' then view = v end end
    LOG(string.format('SC2GROUP VIEW %.9g %.9g %.9g %.9g %.9g %.9g',
        view.Width(), view.Height(), GetFrame(0).Width(), GetFrame(0).Height(),camera:GetMinZoom(),camera:GetMaxZoom()))
    local units = {}
    -- Project only the three controllable starting units. Make the test
    -- independent of desktop mouse position and world label placement.
    for id=0,2 do
        local u = GetUnitById(id)
        local world = u:GetPosition()
        LOG(string.format('SC2GROUP WORLD %d %.9g %.9g %.9g',id,world[1],world[2],world[3]))
        local p = view:Project(world)
        local x,y = p[1] or p.x,p[2] or p.y
        LOG(string.format('SC2GROUP PROJECT %d %.5g %.5g',id,x,y))
        if x >= 0 and x < 1280 and y >= 0 and y < 768 then table.insert(units,u) end
    end
    return units
end
local function play(t)
    if step == 1 and t >= 15 then
        mapping = import('/lua/keymap/keymapper.lua').GetKeyMappings(false)
        selection = import('/lua/ui/game/selection.lua')
        camera = GetCamera('WorldCamera')
        camera:SnapTo({669.5,19.3359375,345.5},{math.pi,math.pi/2,0},60)
        position('initial')
        local units = opening()
        SelectUnits(units)
        report('box')
        SelectUnits(EntityCategoryFilterDown(categories.uul0002,GetSelectedUnits()))
        report('include')
        action('Ctrl-1')
        report('assign')
        SelectUnits(units)
        SelectUnits(EntityCategoryFilterDown(categories.ALLUNITS-categories.uul0002,GetSelectedUnits()))
        report('exclude')
        action('Shift-1')
        report('append')
        local now = 80
        local clock = selection.GetSystemTimeSeconds
        selection.GetSystemTimeSeconds = function() return now end
        action('1')
        report('recall')
        now = 81.125
        action('1')
        position('single')
        now = 82.125
        action('1')
        report('focus')
        selection.GetSystemTimeSeconds = clock
        position('target')
        step = 2
    elseif step == 2 and t >= 38 then
        position('focus')
        action('Comma')
        report('commander')
        position('commander')
        step = 3
    elseif step == 3 and t >= 50 then
        SelectUnits({GetUnitById(0)})
        local selected=GetSelectedUnits() or {}
        LOG('SC2GROUP CURRENT '..table.getn(selected)..' '..tostring(selected[1] and selected[1]:GetEntityId()))
        command = import('/lua/ui/game/commandmode.lua')
        command.AddStartBehavior(function(name,data)
            LOG('SC2GROUP START ' .. tostring(name) .. ' ' .. tostring(data and data.name))
        end)
        for _,key in ipairs({'A','Shift-P','R','C','E','M','Shift-M'}) do
            LOG('SC2GROUP BIND ' .. key .. ' ' .. tostring(mapping[key].action))
            action(key)
            local name,data = command.GetCommandMode()
            LOG('SC2GROUP MODE ' .. key .. ' ' .. tostring(name) .. ' ' .. tostring(data and data.name))
            if name then command.EndCommandMode(true) end
        end
        step = 4
    elseif step == 4 and t >= 55 then
        local name,data = command.GetCommandMode()
        LOG('SC2GROUP LATE ' .. tostring(name) .. ' ' .. tostring(data and data.name))
        LOG(string.format('SC2GROUP LIMITS %.9g %.9g',camera:GetMinZoom(),camera:GetMaxZoom()))
        position('start')
        action('Q')
        position('near')
        action('Q')
        position('nearer')
        action('W')
        position('out')
        step = 5
    elseif step == 5 and t >= 60 then
        action('V')
        step = 6
    elseif step == 6 and t >= 80 then
        position('wide')
        action('V')
        step = 7
    elseif step == 7 and t >= 100 then
        position('return')
        camera:MoveTo({705,19.3359375,345.5},{math.pi,math.pi/2,0},60,0.35)
        step = 8
    elseif step == 8 and t >= 110 then
        position('pan')
        action('Comma')
        position('jump')
        local minimap = import('/lua/ui/game/minimap.lua').controls
        local mini = minimap.miniMap
        LOG(string.format('SC2GROUP MINI %d %.9g %.9g %.9g %.9g',
            minimap.displayGroup:IsHidden() and 0 or 1,mini.Left(),mini.Top(),mini.Width(),mini.Height()))
        minimap.displayGroup:Show()
        step = 9
    elseif step == 9 and t >= 120 then
        local tgt=assert(GetUnitById(3),'Tank missing')
        SelectUnits({tgt})
        LOG('SC2GROUP CHOSEN '..tostring(tgt:GetEntityId())..' '..tostring(mapping['T'].action))
        action('T')
        step = 10
    elseif step == 10 and t >= 133 then
        local tank = assert(GetUnitById(3),'Unit left before tracking')
        tankId = tank:GetEntityId()
        local p = tank:GetPosition()
        LOG(string.format('SC2GROUP TANK %d %.9g %.9g',tank:GetEntityId(),p[1],p[3]))
        position('tracking')
        step = 11
    elseif step == 11 and t >= 168 then
        local tank = assert(GetUnitById(3),'Tracked tank disappeared')
        local p = tank:GetPosition()
        LOG(string.format('SC2GROUP MOVED %d %.9g %.9g',tank:GetEntityId(),p[1],p[3]))
        position('tracked')
        action('T')
        step = 12
    elseif step == 12 and t >= 185 then
        local minimap = import('/lua/ui/game/minimap.lua').controls
        local mini = minimap.miniMap
        local active = assert(GetCamera('MiniMap'),'No minimap camera')
        local pos = active:GetFocusPosition()
        LOG(string.format('SC2GROUP MAP %d %.9g %.9g %.9g %.9g %.9g',
            minimap.displayGroup:IsHidden() and 0 or 1,mini.Width(),mini.Height(),pos[1],pos[3],active:GetZoom()))
        for i,p in ipairs({{512,18.13,512},{586.666687,18.13,464}}) do
            local s=mini:Project(p)
            LOG(string.format('SC2GROUP DOT %d %.9g %.9g %.9g %.9g',i,s[1] or s.x,s[2] or s.y,mini.Left(),mini.Top()))
        end
        minimap.displayGroup:Hide()
        LOG('SC2GROUP MINIMIZED ' .. tostring(minimap.displayGroup:IsHidden()))
        action('Comma')
        position('settled')
        action('Q')
        position('settledQ')
        action('Q')
        position('settledQQ')
        action('W')
        position('settledW')
        action('V')
        step = 13
    elseif step == 13 and t >= 205 then
        position('map')
        action('V')
        step = 14
    elseif step == 14 and t >= 228 then
        position('back')
        step = 15
    end
end
function OnSync()
    original()
    if step == 0 then return end
    local t = GameTick()
    if t == 10 then
        local stored = GetEconomyTotals().stored
        LOG(string.format('SC2GROUP HUD %d %.9g %.9g %.9g',t,GetGameTimeSeconds(),stored.MASS or stored.Mass or -1,stored.ENERGY or stored.Energy or -1))
    end
    local ok,message = pcall(play,t)
    if not ok then LOG('SC2GROUP ERROR ' .. tostring(message)) end
    if not ok or t >= 232 then
        LOG('SC2GROUP END ' .. tostring(step))
        step = 0
        ExitApplication()
    end
end
