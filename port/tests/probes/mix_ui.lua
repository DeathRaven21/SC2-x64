-- Local harness. Use only on a private test copy with a muted profile.
-- Run the reference match with /verboseaudio, including the stock banks.
local previousSync=OnSync
local started=false
local function tryCombat()
    LOG("SC2MIX TICK "..tostring(GameTick()))
    SetVolume("master",0)
    local u=GetUnitBlueprintByName("uul0001")
    local t=GetUnitBlueprintByName("uul0101")
    local function weapon(bp,field)
        local incoming=bp.Weapons or bp.Weapon or {}
        if type(incoming[1])=="string" then
            local function read(def) incoming=def.Weapons or {} end
            local ok,msg=pcall(doscript,bp.Source,{UnitBlueprint=read})
            if not ok then LOG("SC2MIX BP "..tostring(msg)) end
        end
        for _,item in ipairs(incoming) do
            if item.Audio and item.Audio[field] then return item.Audio[field] end
        end
    end
    LOG("SC2MIX MUTE "..tostring(GetVolume("master")))
    local function request(label,event)
        if not event then
            LOG("SC2MIX MISSING "..label)
            return
        end
        local h=PlaySound(event)
        LOG("SC2MIX PLAY "..label.." "..tostring(h~=nil).." "..event)
        return h
    end
    request("select",u.Audio.UISelection)
    request("move",u.Audio.StartMove)
    request("step",u.Audio.FootFallGeneric)
    request("halt",u.Audio.StopMove)
    request("commander",weapon(u,"Fire"))
    local loop=request("track",t.Audio.AmbientMove)
    request("tank",weapon(t,"RackSalvoBeginFire"))
    request("blast",t.Audio.Killed)
    request("destroy",u.Audio.Killed)
    if loop then
        StopSound(loop,true)
        LOG("SC2MIX STOP track")
    end
    LOG("SC2MIX END")
end
function OnSync()
    previousSync()
    if GameTick()>=8 and GameTick()<=12 then
        LOG("SC2CLOCK "..tostring(GameTick()).." "..tostring(GetGameTimeSeconds()).." "..tostring(GameTime()))
    end
    if started or GameTick()<10 then return end
    started=true
    local ok,err=pcall(tryCombat)
    if not ok then LOG("SC2MIX ERROR "..tostring(err)) end
    ForkThread(function()
        WaitSeconds(3)
        ExitApplication()
    end)
end
