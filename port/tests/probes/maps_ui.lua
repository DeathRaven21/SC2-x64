-- Local harness. Open construction and research with the original bindings.
local original = OnSync
local keys,build,unit
local stage = 1
local entered = 0
local retried = false
local function inspect(t)
    if stage == 1 and t >= 5 then
        keys = import('/lua/keymap/keymapper.lua').GetKeyMappings(false)
        build = import('/lua/ui/game/buildmode.lua')
        unit = GetUnitById(0)
        if not unit or not SessionIsActive() then return end
        SelectUnits({unit})
        stage = 2
    elseif stage == 2 and t >= 10 then
        local selected = GetSelectedUnits()
        if not selected or selected[1] ~= unit then
            SelectUnits({unit})
            selected = GetSelectedUnits()
        end
        if not selected or selected[1] ~= unit or not UIIsConstructionEnabled() then return end
        local _,toggles,allowed = GetUnitCommandData(selected)
        local list = EntityCategoryGetUnitList(allowed)
        local generator = '-'
        local basic = EntityCategoryGetUnitList(allowed * categories.UIBASICSORTCATEGORY)
        table.sort(basic)
        LOG('SC2MAP BASIC ' .. table.concat(basic,' '))
        table.sort(list)
        LOG('SC2MAP CATALOG ' .. table.concat(list,' '))
        for _,bp in ipairs(list) do
            if string.sub(bp,-4) == '0702' then generator = bp end
        end
        LOG(string.format('SC2MAP BUILD %s %d %d %d',generator,table.getn(list),
                          table.getn(selected),UIIsConstructionEnabled() and 1 or 0))
        if not build.IsInBuildMode() then ConExecute(keys.B.action) end
        entered = t
        stage = 3
    elseif stage == 3 and t >= entered+5 then
        if not build.IsInBuildMode() and not retried then
            retried = true
            SelectUnits({unit})
            ConExecute(keys.B.action)
            entered = t
            return
        end
        LOG('SC2MAP MODE ' .. tostring(build.IsInBuildMode()))
        build.ResetBuildMode()
        ConExecute(keys.Tab.action)
        entered = t
        stage = 4
    elseif stage == 4 and t >= entered+8 then
        local prefix = string.sub(unit:GetBlueprint().BlueprintId,1,2)
        local faction = ({uu='UEF',uc='CYBRAN',ui='ILLUMINATE'})[prefix]
        local layout = import('/lua/ui/game/research/research_layout.lua').research_layout
        local defs = import('/lua/sim/Research.lua').ResearchDefinitions
        local tabs,land = 0,0
        for _,name in ipairs({'LAND','AIR','NAVAL','STRUCTURES','COMMANDER'}) do
            local group = layout[faction..'_'..name]
            if group then
                tabs = tabs+1
                if name == 'LAND' then
                    for k,_ in pairs(group) do if defs[k] then land = land+1 end end
                end
            end
        end
        LOG(string.format('SC2MAP RESEARCH %s %d %d %s',faction,tabs,land,keys.Tab.action))
        ConExecute(keys.Tab.action)
        stage = 5
    end
end
function OnSync()
    original()
    if stage == 6 then return end
    local t = GameTick()
    local ok,message = pcall(inspect,t)
    if not ok then LOG('SC2MAP ERROR ' .. tostring(message)) end
    if not ok or (stage == 5 and t >= 35) or t >= 70 then
        LOG(string.format('SC2MAP EXIT %d %d',t,stage))
        stage = 6
        ExitApplication()
    end
end
