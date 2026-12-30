-- Private offline skirmish observation. Pay for and deploy a Fatboy II.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    local function log(row)
        emit('SC2GANTRY ' .. row)
    end
    local function place(bp,army,x,z)
        return assert(CreateUnit(bp,army,x,GetTerrainHeight(x,z),z))
    end
    ForkThread(function()
        local brain = ArmyBrains[1]
        local gantry = place('uub0011',1,780,331)
        brain:GiveResource('MASS',850)
        brain:GiveResource('ENERGY',2800)
        brain:GiveResource('RESEARCH',20)
        local vehicle,victim,release,gun,original
        local fired = 0
        local techs = {'ULB_RANGE','ULU_ARTILLERY','ULU_FATBOY'}
        while true do
            local t = GetGameTick()
            local mask = 0
            for i,tech in ipairs(techs) do
                if t == 11+i*20 then brain:StartResearch(tech,1) end
                if brain:HasResearched(tech) then mask = mask+2^(i-1) end
            end
            if t == 91 then IssueBuildFactory({gantry},'uux0101',1) end
            if t >= 91 and not vehicle then
                for _,u in ipairs(brain:GetListOfUnits(categories.ALLUNITS,false) or {}) do
                    if not u:IsDead() and u:GetBlueprint().BlueprintId == 'uux0101' then vehicle = u end
                end
            end
            local q = gantry:GetDetailedCommandQueue()
            local cmd = q[1] and q[1].type or '-'
            if vehicle and not release and not vehicle:IsBeingBuilt()
                and vehicle:GetParent() ~= gantry and not q[1] then
                release = t
                gun = assert(vehicle:GetWeapon('MainTurret01'))
                original = gun.CreateProjectileAtMuzzle
                gun.CreateProjectileAtMuzzle = function(self,muzzle)
                    original(self,muzzle)
                    fired = fired+1
                    log(string.format('F %d %s %.9g',GetGameTick(),self:GetBlueprint().Label,self:GetBlueprint().Damage))
                end
                victim = place('uub0801',2,850,340)
                IssueAttack({vehicle},victim)
            end
            local hp = victim and victim:GetHealth() or -1
            local p = vehicle and vehicle:GetPosition() or {0,0,0}
            log(string.format('G %d %d %.9g %.9g %.9g %s %d %.9g %.9g %.9g %.9g %d %d %.9g',
                t,mask,brain:GetEconomyStored('MASS'),brain:GetEconomyStored('ENERGY'),brain:GetEconomyStored('RESEARCH'),
                cmd,vehicle and vehicle:GetEntityId() or -1,vehicle and vehicle:GetFractionComplete() or 0,
                p[1],p[2],p[3],release or 0,fired,hp))
            if t >= 1660 then break end
            WaitTicks(2)
        end
        -- The original can continue simulating during UI shutdown. Restore
        -- the muzzle handler before declaring the observation complete.
        if gun then gun.CreateProjectileAtMuzzle = original end
        log('END ' .. tostring(GetGameTick()))
    end)
end
if SC2_TEST_LOG then
    observe()
else
    local originalBeginSession = BeginSession
    function BeginSession()
        originalBeginSession()
        observe()
    end
end
