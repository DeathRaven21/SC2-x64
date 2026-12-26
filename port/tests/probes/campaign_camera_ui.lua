-- Local harness. Capture visible camera data once control returns to the player.
local original = OnSync
local active
local done
local function sample()
    local c=GetCamera('WorldCamera')
    local s=c:SaveSettings()
    LOG(string.format("SC2CAM POSE %.3f %.9g %.9g %.9g %.9g %.9g %.9g",GetGameTimeSeconds(),s.Focus[1],s.Focus[2],s.Focus[3],s.Zoom,s.Heading,s.Pitch))
end
function OnSync()
    local ready = Sync.LoadAllowPlayerReady
    local back = Sync.DeactivateUI == false
    if Sync.CameraRequests then
        for i,entry in pairs(Sync.CameraRequests) do
            LOG("SC2CAM REQUEST "..tostring(GetGameTimeSeconds()).." "..tostring(entry.Type or entry.Exec))
        end
        if GetGameTimeSeconds()>0 then pcall(sample) end
    end
    original()
    if ready then
        ForkThread(function()
            WaitSeconds(1)
            if SessionIsPaused() then SessionResume() end
        end)
    end
    local t=GetGameTimeSeconds()
    if back and not active then active=t end
    if (t>0 and t<1) or (active and t-active<4) then
        local ok,err=pcall(sample)
        if not ok then LOG("SC2CAM ERROR "..tostring(err)) end
    end
    if not done and ((active and t-active>=4) or t>100) then
        done=true
        LOG("SC2CAM EXIT "..t)
        ExitApplication()
    end
end
