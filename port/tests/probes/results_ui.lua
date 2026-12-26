-- Local harness. Observe the actual player messages, music request and end tick.
local victory = false
local original = OnSync
local first = true
local scheduled = false
local mapping
local function event(name,value)
    LOG('SC2RESULT ' .. name .. ' ' .. tostring(GameTick()) .. ' ' .. tostring(value))
end
local function install()
    local music = import('/lua/user/UserMusic.lua')
    local play = music.SetMusicEvent
    music.SetMusicEvent = function(name)
        if name == 'SC2/MUSIC/MP/Win' or name == 'SC2/MUSIC/MP/Lose' then event('CUE',name) end
        return play(name)
    end
    local display = import('/lua/ui/game/textdisplay.lua')
    local show = display.PrintToScreen
    display.PrintToScreen = function(data)
        if data.duration == 15 then
            local localPlayer = data.text == LOC('<LOC GAMERESULT_0000>Victory!') or
                                data.text == LOC('<LOC GAMERESULT_0001>You have been defeated!')
            event('MESSAGE',tostring(data.size)..' '..tostring(data.duration)..' '..tostring(data.location)..' '..(localPlayer and data.text or 'other'))
        end
        return show(data)
    end
    mapping = import('/lua/keymap/keymapper.lua').GetKeyMappings(false)
    event('READY',victory)
    if not victory then
        event('SPEED',GetGameSpeed())
        SetGameSpeed(1)
    end
end
local function inspect(reports)
    local t = GameTick()
    if not victory and (t == 20 or t == 34 or t == 48) then
        event('SPEED',GetGameSpeed())
        SelectUnits({GetUnitById(0)})
        ConExecute(mapping['Ctrl-K'].action)
        event('CTRLK',table.getn(GetSelectedUnits() or {}))
    end
    if reports and next(reports) then
        for _,result in pairs(reports) do
            event('ARMY',tostring(result[1])..' '..tostring(result[2]))
        end
        if not scheduled then
            scheduled = true
            event('VICTORY',SessionGetScenarioInfo().MapVictory)
            ForkThread(function()
                local count = 0
                while not SessionIsGameOver() and count<95 do
                    WaitSeconds(0.25)
                    count = count+1
                end
                event('END',SessionIsGameOver())
                WaitSeconds(1)
                ExitApplication()
            end)
        end
    end
end
function OnSync()
    if first and GameTick()>=8 then
        first = false
        local ok,why = pcall(install)
        if not ok then event('ERROR',why) end
    end
    local reports = Sync and Sync.GameResult
    if reports then event('RECEIVED',GetFocusArmy()) end
    local valid,reason = pcall(original)
    if not valid then event('SYNCERROR',reason) end
    local ok,why = pcall(inspect,reports)
    if not ok or not valid then event('ERROR',why or reason);ExitApplication() end
end
