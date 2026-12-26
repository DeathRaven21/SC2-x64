-- Local harness. Ask the PC renderer for its own output.
local old=OnSync
local started=false
function OnSync()
    old()
    if started or GetGameTimeSeconds()<2 then return end
    started=true
    ForkThread(function()
        WaitSeconds(1)
        LOG("SC2PIX OPTIONS "..tostring(GetOptions('primary_adapter')).." "..tostring(GetOptions('antialiasing')).." "..tostring(GetOptions('vsync')))
        local function capture()
            local ok,e=pcall(ConExecute, 'dump_Frame "OUTPUT_DIRECTORY"')
            LOG("SC2PIX DUMP "..tostring(ok).." "..tostring(e))
        end
        capture()
        WaitSeconds(2)
        capture()
        WaitSeconds(3)
        LOG('SC2PIX DONE')
        ExitApplication()
    end)
end
