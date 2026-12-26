-- Private offline skirmish observation. Report dimensions and both live commanders.
local initial = BeginSession
function BeginSession()
    initial()
    ForkThread(function()
        local info = ScenarioInfo
        local w,h = info.size[1],info.size[2]
        local area = (info.MapData or {}).PlayableRect or {0,0,w,h}
        LOG(string.format('SC2MAP WORLD %s %d %d %d %d %d %d',string.lower(info.map),w,h,
                          area[1],area[2],area[3],area[4]))
        for i,army in ipairs(ArmyBrains) do
            local x,z = army:GetArmyStartPos()
            local unit = GetEntityById((i-1)*1048576)
            local p = unit:GetPosition()
            LOG(string.format('SC2MAP SPAWN %d %s %.9g %.9g %.9g %.9g',i,
                              unit:GetBlueprint().BlueprintId,x,z,p[1],p[3]))
        end
        while GetGameTick() < 30 do WaitTicks(2) end
        LOG('SC2MAP END ' .. tostring(GetGameTick()))
    end)
end
