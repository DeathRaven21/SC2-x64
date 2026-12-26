-- Private offline skirmish observation. A shield under fire and two radar reclaims.
local function observe()
    local emit = SC2_TEST_LOG or LOG
    local function line(s)
        emit('SC2SALVAGE ' .. s)
    end
    local function spawn(id,army,x,z)
        return assert(CreateUnit(id,army,x,GetTerrainHeight(x,z),z))
    end
    ForkThread(function()
        local economy = ArmyBrains[1]
        local engineer = GetEntityById(1)
        local generator = spawn('uub0202',1,842,340)
        local station = spawn('uub0801',1,833,348)
        local gun,down,radar,wreck
        local phase = 0
        local x,z
        while true do
            local t = GetGameTick()
            if t == 20 or t == 380 then
                local p = engineer:GetPosition()
                x,z = p[1]-8,p[3]-(t == 20 and 0 or 6)
                radar = spawn('uub0301',1,x,z)
                phase = phase+1
            end
            if t == 30 then
                radar:SetHealth(radar,500)
                IssueReclaim({engineer},radar)
                phase = 2
            end
            if t == 390 then
                radar:Kill()
                phase = 4
            end
            if phase == 4 and t > 390 then
                local nearby = GetReclaimablesInRect(x-1,z-1,x+1,z+1) or {}
                for _,obj in ipairs(nearby) do
                    if obj ~= radar and obj:GetHealth() == 900 then
                        wreck = obj
                        IssueReclaim({engineer},obj)
                        phase = 5
                        break
                    end
                end
            end
            if t == 41 then
                gun = spawn('uux0101',2,785,335)
                IssueAttack({gun},station)
            end
            if t >= 40 then
                local hp = generator.MyShield:GetHealth()
                if hp <= 0 and not down then
                    down = t
                    gun:Destroy()
                end
                line(string.format('D %d %.9g %.9g %.9g',t,hp,generator:GetHealth(),station:GetHealth()))
            end
            if t <= 550 then
                local q = engineer:GetDetailedCommandQueue()
                local p = engineer:GetPosition()
                local health = -1
                if phase == 5 and not wreck:BeenDestroyed() then health = wreck:GetHealth()
                elseif radar and not radar:BeenDestroyed() then health = radar:GetHealth() end
                line(string.format('R %d %d %.9g %s %.9g %.9g %.9g %.9g %.9g %.9g',t,phase,health,
                    q[1] and q[1].type or '-',p[1],p[3],economy:GetEconomyStored('MASS'),
                    economy:GetEconomyStored('ENERGY'),economy:GetEconomyIncome('MASS'),economy:GetEconomyIncome('ENERGY')))
            end
            if t >= 850 then break end
            WaitTicks(2)
        end
        line('END ' .. tostring(GetGameTick()))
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
