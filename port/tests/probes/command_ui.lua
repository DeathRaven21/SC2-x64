-- Local harness. Drive the active PC bindings and use normal research orders.
local original = OnSync
local stage,nextTick,step = 1,35,1
local group,leader,tank,mapping,definitions
local tech = {'UCB_HEALTH','UCB_REGENERATION','UCA_HUNKER'}
local function log(name,a,b,c,d,e)
    local text = 'SC2ORDERS ' .. name .. ' ' .. tostring(GameTick())
    for _,v in ipairs({a,b,c,d,e}) do text = text .. ' ' .. tostring(v) end
    LOG(text)
end
local function key(name)
    local action = mapping[name].action
    log('KEY',name,action)
    ConExecute(action)
end
local function advance(delay)
    stage = stage+1
    nextTick = GameTick()+delay
end
local function play()
    if GameTick() < nextTick then return end
    if stage == 1 then
        leader,tank = GetUnitById(0),GetUnitById(3)
        group = {leader,tank}
        mapping = import('/lua/keymap/keymapper.lua').GetKeyMappings(false)
        definitions = import('/lua/sim/Research.lua').ResearchDefinitions
        log('START',GetFocusArmy(),leader:GetEntityId(),tank:GetEntityId(),GetFireState(group))
        SelectUnits({tank})
        key('LeftBracket')
        advance(28)
    elseif stage == 2 then
        SelectUnits(group)
        log('MIXED',GetFireState(group),GetFireState({leader}),GetFireState({tank}))
        key('LeftBracket')
        advance(28)
    elseif stage == 3 then
        log('CYCLED',GetFireState(group),GetFireState({leader}),GetFireState({tank}))
        SetFireState(group,'HoldGround')
        advance(28)
    elseif stage == 4 then
        log('GROUND',GetFireState(group),GetFireState({leader}),GetFireState({tank}))
        SelectUnits({leader})
        key('Tab')
        SetGameSpeed(10)
        advance(22)
    elseif stage == 5 then
        local roots = import('/lua/ui/game/research/research_grid.lua').research_grid.initial_research
        local trees = import('/lua/ui/game/research/research_layout.lua').research_layout
        for _,suffix in ipairs({'LAND','AIR','NAVAL','STRUCTURES','COMMANDER'}) do
            local tab = 'UEF_' .. suffix
            local cell = roots[tab]
            local available = 0
            for id,_ in pairs(trees[tab]) do
                if definitions[id] then available = available+1 else log('UNUSED',tab,id) end
            end
            log('TAB',tab,cell,available,definitions[cell].COST)
        end
        log('COSTS',definitions[tech[1]].COST,definitions[tech[2]].COST,definitions[tech[3]].COST)
        advance(15)
    elseif stage == 6 then
        local name = tech[step]
        local id,cost = GetResearchId(name),definitions[name].COST
        local available = GetEconomyTotals().stored.RESEARCH - GetResearchCosts()
        if available >= cost then
            log('BUY',name,id,cost,available)
            IssueResearchCommand(id,cost,GetResearchLevel(id))
            log('PREDICT',name,GetResearchCosts(),GetResearchLevel(id))
            advance(32)
        end
    elseif stage == 7 then
        local name = tech[step]
        local id = GetResearchId(name)
        log('COMPLETE',name,IsCompletedResearch(id),GetResearchLevel(id),GetEconomyTotals().stored.RESEARCH)
        if step < 3 then
            step = step+1
            stage = 6
            nextTick = GameTick()+15
        else
            key('Tab')
            advance(30)
        end
    elseif stage == 8 then
        log('BEFORE',table.getn(GetSelectedUnits() or {}))
        SelectUnits({leader})
        log('READY',IsHunkered({leader}),leader:IsAbilityEnabled('acu_hunker'),table.getn(GetSelectedUnits() or {}))
        key('K')
        advance(36)
    elseif stage == 9 then
        log('ACTIVE',IsHunkered({leader}),table.getn(GetSelectedUnits() or {}))
        key('K')
        advance(18)
    elseif stage == 10 then
        log('COOLING',IsHunkered({leader}))
        advance(70)
    elseif stage == 11 then
        log('AGAIN',IsHunkered({leader}))
        key('K')
        advance(22)
    elseif stage == 12 then
        log('SECOND',IsHunkered({leader}))
        advance(1)
    end
end
local done = false
function OnSync()
    original()
    if done then return end
    local ok,msg = pcall(play)
    if not ok then log('ERROR',msg) end
    if not ok or GameTick() >= 2460 then
        done = true
        log('STOP',stage)
        ExitApplication()
    end
end
