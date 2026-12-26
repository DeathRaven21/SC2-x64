-- Local harness. Enter from the PC title before starting a local game.
local originalFront = StartFrontEndUI
local originalGame = StartGameUI
local opened = false

function StartFrontEndUI()
    originalFront()
    if opened then return end
    opened = true
    LOG("SC2TITLE FRONT "..tostring(UseNewFrontend()).." "..tostring(SessionIsActive()))
    ForkThread(function()
        WaitSeconds(3)
        if SessionIsActive() then return end
        LOG("SC2TITLE READY "..tostring(GetNumRootFrames()))
        local launch = import('/lua/SinglePlayerLaunch.lua')
        launch.StartCommandLineSession("SC2_MP_105",false)
    end)
end
function StartGameUI()
    originalGame()
    LOG("SC2TITLE GAME "..tostring(SessionIsActive()))
end
-- Use the built-in no-logo route on the test installation.
function StartSplashScreen()
    EngineStartFrontEndUI()
end
