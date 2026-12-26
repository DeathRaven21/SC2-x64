-- Private offline skirmish observation. Compare the PC to player end-of-beat frames.
local onLoad=OnPostLoad
function OnPostLoad()
    onLoad()
    assert(GetGameTick()==5900,"Expected the late team save")
    LOG("SC2LAB LOAD 5900")
    ForkThread(function()
        -- A script running during the next step sees the last completed physics update.
        local last=5900
        while last<6061 do
            local tick=GetGameTick()
            if tick>last then
                assert(tick==last+1,"Missed a simulation step")
                last=tick
                local count=0
                for _,brain in ipairs(ArmyBrains) do
                    for _,unit in pairs(brain:GetListOfUnits(categories.ALLUNITS,false) or {}) do
                        if not unit:IsDead() and unit:GetUnitId()=="uca0021" then
                            local p=unit:GetPosition()
                            local x,y,z=unit:GetVelocity()
                            LOG(string.format("SC2MOTION U %d %s %.9g %.9g %.9g %.9g %.9g %.9g",
                                tick,unit:GetEntityId(),p[1],p[2],p[3],x,y,z))
                            count=count+1
                        end
                    end
                end
                LOG(string.format("SC2MOTION T %d %d",tick,count))
            end
            if tick<6061 then WaitTicks(2) end
        end
        LOG("SC2MOTION END "..tostring(GetGameTick()))
    end)
end

local early=BeginSession
function BeginSession()
    early()
    LOG('SC2PRE START '..tostring(GetGameTick()))
    ForkThread(function()
        local last=-1
        while GetGameTick()<=5900 do
            local t=GetGameTick()
            if t~=last and (math.mod(t,250)==0 or t==4180 or t==5899 or t==5900) then
                local count=0
                for _,brain in ipairs(ArmyBrains) do
                    for _,u in pairs(brain:GetListOfUnits(categories.ALLUNITS,false) or {}) do
                        if not u:IsDead() then count=count+1 end
                    end
                end
                LOG(string.format("SC2PRE T %d %d",t,count))
                last=t
            end
            WaitTicks(2)
        end
    end)
end
