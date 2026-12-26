-- Local harness. End only this private mission.
local original=OnSync
local done=false
function OnSync()
    local ready=Sync.LoadAllowPlayerReady
    local result=Sync.OperationComplete
    if Sync.SetSelection then
        for _,id in pairs(Sync.SetSelection) do
            local unit=GetUnitById(id)
            LOG("SC2POD BEGIN "..tostring(id).." "..tostring(unit and type(unit.GetArmy) or 'missing'))
        end
        original()
        LOG("SC2POD RETURN")
    else
        original()
    end
    if ready then
        ForkThread(function()
            WaitSeconds(1)
            if SessionIsPaused() then SessionResume() end
            SetGameSpeed(10)
        end)
    end
    if not done and result then
        done=true
        LOG("SC2POD RESULT "..tostring(result.opKey).." "..tostring(result.difficulty).." "..tostring(result.success))
        LOG("SC2COIL EXIT")
        ExitApplication()
    end
end
