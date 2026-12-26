-- Local harness. Exercise the title's opt-in native test adapter.
-- Without a lab adapter this hook only reports the opened settings.
local action=SC2_TEST_OPTIONS
local original=StartFrontEndUI
local launched=false
function StartFrontEndUI()
    original()
    if launched then return end
    launched=true
    ForkThread(function()
        WaitSeconds(3)
        local safe=not SessionIsActive() and GetPreference("sc2_parity_private","none")=="lab-26"
        local function report(stage)
            LOG(string.format("SC2PREF %s %s %s %s %s %s",stage,tostring(safe),tostring(GetOptions("primary_adapter")),
                tostring(GetOptions("vsync")),tostring(GetOptions("antialiasing")),tostring(GetOptions("fidelity_presets"))))
        end
        report("OPEN")
        if safe and type(action)=="function" then
            LOG("SC2PREF EDITING")
            action()
            WaitSeconds(1)
            UIOptionsSetValue("vsync",1,false)
            UIOptionsSetValue("antialiasing",0,false)
            WaitSeconds(1)
            report("PENDING")
            action()
            WaitSeconds(3)
            report("AFTER")
        end
        WaitSeconds(2)
        LOG("SC2PREF EXIT")
        ExitApplication()
    end)
end
function StartSplashScreen()
    EngineStartFrontEndUI()
end
