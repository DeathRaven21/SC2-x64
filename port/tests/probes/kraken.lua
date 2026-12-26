-- Private offline skirmish observation. Stop a moving Kraken on its death tick.
local record = SC2_TEST_LOG or LOG

local function test()
    local t = GetGameTick()
    local vessel = CreateUnitHPR('ucx0113', 1, 526, GetSurfaceHeight(526,831), 831, 0,0,0)
    if not vessel then record('SC2SEA SPAWN FAILED') return end
    record('SC2SEA START '..t..' '..tostring(vessel:GetCurrentLayer()))
    local original = vessel.OnMotionHorzEventChange
    local fired = false
    vessel.OnMotionHorzEventChange = function(self,new,old)
        local weapon = self:GetWeapon('BodyAim')
        record('SC2SEA MOVE '..GetGameTick()..' '..tostring(new)..' '..tostring(old)..' '..tostring(self:IsDead())..' '..type(weapon)..' '..tostring(self.packed))
        local ok,why=pcall(original,self,new,old)
        record('SC2SEA RESULT '..GetGameTick()..' '..tostring(ok)..' '..tostring(why))
        if new=='Cruise' and not fired then
            fired = true
            self:Kill()
            record('SC2SEA AFTER '..GetGameTick()..' '..tostring(self:IsDead())..' '..type(self:GetWeapon('BodyAim')))
        end
    end
    IssueMove({vessel},Vector(512,GetSurfaceHeight(512,804),804))
    for k=1,35 do
        WaitTicks(1)
        if fired then
            record('SC2SEA NEXT '..GetGameTick()..' '..tostring(vessel:IsDead())..' '..type(vessel:GetWeapon('BodyAim')))
            break
        end
    end
    WaitTicks(6)
    record('SC2SEA END '..GetGameTick()..' '..tostring(fired))
end
local function observe()
    ForkThread(function()
        while GetGameTick() < 50 do WaitTicks(1) end
        test()
    end)
end

if SC2_TEST_LOG then
    observe()
else
    local base = BeginSession
    function BeginSession()
        base()
        observe()
    end
end
