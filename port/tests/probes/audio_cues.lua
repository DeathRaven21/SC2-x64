-- Local harness. Numeric event markers in a private test match.
-- Use SC2_MP_001. Set near to true for the player's --near run.
local near = false
local attempts={
  {20,"menu","UI",9,"SC2/SC2/Interface/Frontend/snd_UI_PC_Frontend_Select"},
  {35,"select","SoundFX",9,"SC2/SC2/Selection/snd_GENERIC_Select_LAND"},
  {50,"move","SoundFX",9,"SC2/SC2/Commanders/UEF/UUL0001/snd_UUL0001_ACU_Move_Step"},
  {65,"halt","SoundFX",9,"SC2/SC2/Commanders/UEF/UUL0001/snd_UUL0001_ACU_Move_Stop"},
  {80,"weapon","SoundFX",10,"SC2/SC2/Units/UEF/UUL0101/snd_UUL0101_Tank_Cannon_Dbl"},
  {96,"explosion","SoundFX",11,"SC2/SC2/Units/UEF/UUL0101/snd_UUL0101_Tank_Destroy"},
  {114,"voice","VO",21,"SC2/VOC/COMPUTER/VOC_SC2_COMPUTER"},
  {143,"result","music",22,"SC2/MUSIC/MP/Win"},
  {173,"lose","music",22,"SC2/MUSIC/MP/Lose"},
}
local savedSync=OnSync
local audioIndex=1
local active=nil
local stopping=0
local configured=false
local exiting=false
local function setbus(bus)
    for _,b in ipairs({'UI','VO','music','SoundFX'}) do
        SetCategoryMute(b,bus~=b)
        SetVolume(b,1)
    end
end
local function advance()
    local t=GameTick()
    if t<8 or exiting then return end
    if not configured then
        SetVolume('master',0)
        local focus = near and {8.5,12,8.5} or {669.5,19.3359375,345.5}
        GetCamera("WorldCamera"):SnapTo(focus,{math.pi,math.pi/2,0},near and 24 or 60)
        setbus('')
        SetCategoryMute('SoundFX/DUCKING/ENV',true)
        SetCategoryMute('SoundFX/DUCKING/Loops',true)
        SetCategoryMute('No_Duck_VO',true)
        SetCategoryMute('master',false)
        SetVolume('master',0.05)
        LOG('SC2CUE READY '..t..' '..tostring(GetVolume('master')))
        configured=true
    end
    if stopping>0 and t>=stopping then
        if active then StopSound(active,true) end
        active=nil
        stopping=0
        setbus('')
        LOG('SC2CUE STOP '..t)
    end
    local row=attempts[audioIndex]
    if row and t>=row[1] then
        local camera=GetCamera("WorldCamera"):SaveSettings()
        LOG(string.format('SC2EAR %s %.8g %.8g %.8g %.8g %.8g %.8g',row[2],camera.Focus[1],camera.Focus[2],camera.Focus[3],camera.Zoom,camera.Heading,camera.Pitch))
        setbus(row[3])
        -- The live match score shares a layer with the loss cue. Stop it
        -- before the music comparison to match the isolated player test.
        if row[2]=='voice' then
            import('/lua/user/UserMusic.lua').StopMusicEvent()
        end
        active=PlaySound(row[5])
        LOG('SC2CUE PLAY '..row[2]..' '..t..' '..tostring(active~=nil)..' '..tostring(GetVolume(row[3])))
        stopping=t+row[4]
        audioIndex=audioIndex+1
    elseif not row and t>=203 then
        SetVolume('master',0)
        LOG('SC2CUE END '..t)
        exiting=true
        ForkThread(function() WaitSeconds(0.5) ExitApplication() end)
    end
end
function OnSync()
    savedSync()
    local ok,err=pcall(advance)
    if not ok then
        exiting=true
        SetVolume('master',0)
        LOG('SC2CUE FAIL '..tostring(err))
        ForkThread(function() WaitSeconds(0.5) ExitApplication() end)
    end
end
