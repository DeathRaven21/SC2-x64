-- Local harness. Observe the stock camera around UseAbsoluteCoords(false).
local original=OnSync
local done,active,returned
local function sample(stage)
    local c=GetCamera("WorldCamera")
    local s=c:SaveSettings()
    LOG(string.format("SC2TUT %s %.9g %.9g %.9g %.9g %.9g %.9g %.9g",stage,
        GetGameTimeSeconds(),s.Focus[1],s.Focus[2],s.Focus[3],s.Zoom,s.Heading,s.Pitch))
end
function OnSync()
    local ready=Sync.LoadAllowPlayerReady
    local back=Sync.DeactivateUI == false
    local release=false
    if Sync.CameraRequests then
        for k,v in Sync.CameraRequests do
            if v.Type=="CAMERA_USE_ABSOLUTE_COORDS" and not v.Use and v.Name=="WorldCamera" then
                release=true
            end
        end
    end
    if release then sample("BEFORE") end
    original()
    if release then sample("AFTER") end
    if ready then
        ForkThread(function()
            WaitSeconds(1)
            if SessionIsPaused() then SessionResume() end
        end)
    end
    if back and not active then
        active=true
        returned=0
        LOG("SC2TUT INPUT "..GetGameTimeSeconds())
    end
    if active and not done then
        sample("POSE")
        returned=returned+1
        if returned>=3 then
            done=true
            LOG("SC2TUT EXIT")
            ExitApplication()
        end
    end
end
