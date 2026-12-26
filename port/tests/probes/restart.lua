-- Private offline skirmish observation. Check the two commanders after Restart.
local function actors(when)
    local a=GetEntityById(0)
    local b=GetEntityById(1048576)
    if a and b then
        LOG("SC2RESTART ACTORS "..when.." "..tostring(GetGameTick()).." "..a:GetUnitId().." "..b:GetUnitId())
    end
end
local loaded=OnPostLoad
function OnPostLoad()
    loaded()
    LOG("SC2LAB LOAD "..tostring(GetGameTick()))
    actors("loaded")
end
local begin=BeginSession
function BeginSession()
    begin()
    ForkThread(function()
        while GetGameTick()<10 do WaitTicks(2) end
        actors("fresh")
    end)
end
