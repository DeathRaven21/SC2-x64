#pragma once
#include "unitfire_fixture.h"

namespace shieldlua {
using namespace unitspawn;

// The script records the intercepted projectile and passes only the
// unabsorbed fraction through the usual armor and unit damage methods.
constexpr auto callbacks=R"lua(
local M=moho.shield_methods
assert(type(M)=='table' and type(M[1])=='table')
function prepare(n)
    local shapes={'Sphere','box','sPhErE','unknown','Box','Sphere'}
    local desc={Owner=protected_unit,CollisionShape=shapes[n%7+1]}
    if n%4~=2 then
        desc.Health='100'
        desc.RegenRate=0.25
        desc.DrawScale=2
        desc.OwnerShieldTextureSet='Other shield texture'
        desc.ParentOffsetY=0.125
        desc.ParentOffsetX=-0.125
        desc.ParentOffsetZ='0.125'
        desc.DamageAbsorb=0.25
        desc.ReflectChance=0.5
    end
    desc.SizeX=3
    desc.SizeY=3
    desc.SizeZ='3'
    if n%8==0 then desc.PanelArray={Panel_1='DECOR',Panel_2='missing'} end
    if n%8==1 then desc.PanelArray=false end
    setmetatable(desc,{__index={Health=999,ReflectChance=9}})
    field=setmetatable({},{__index=M})
    function field:OnShieldActivate() result=result..'/auto' end
    function field:OnReflectProjectile(other)
        assert(other==shot)
        result=result..'/reflect'
    end
    function field:OnDamage(by,amount,offset,why)
        assert(self==field and by==source and why=='Normal')
        self:OnPanelImpact({1,0,-1})
        local passthrough=amount*(1-self:GetAbsorbPercent())
        result=result..'/absorb/'..tostring(passthrough)
        assert(Damage(by,offset,protected_unit,passthrough,why)==1)
    end
    assert(_c_CreateShield(field,desc)==field)
    assert(field:GetReflectionPercent()==(rawget(desc,'ReflectChance') or 0))
    assert(field:GetAbsorbPercent()==(desc.DamageAbsorb or 0))
    field:SetReflectionPercent(n%3==0 and '1' or 0)
    field:SetAbsorbPercent((n%3+1)*0.25)
    field:OnPanelImpact({0,-1,0})
    if n%5==0 then field:Deactivate(20.25,true);field:Deactivate() end
    if n%5==1 then field:Deactivate(10,true);field:Deactivate(nil,false) end
    if n%5==2 then field:Deactivate(5);field:Activate() end
    if n%5==3 then field:Deactivate(-0.01,0) end
    if n%5==4 then field:DeactivatePanels() end
end
function unit:OnHealthChanged(next,prev)
    result=result..'/hp/'..tostring(next)..'/'..tostring(prev)
end
function unit:OnDamage(by,amount,offset,why)
    assert(by==source and self==aim)
    result=result..'/damage/'..tostring(amount)..'/'..why
    unit_methods.TakeDamage(self,by,amount,why)
    damaged=true
end
local make=unit.GetWeaponClass
function unit:GetWeaponClass(key)
    local cls=make(self,key)
    return setmetatable({},{__call=function(_,owner)
        local weapon=cls(owner)
        function weapon:OnFire()
            source=self.owner
            shot=weapon_methods.CreateProjectile(self,-1)
            local amount=weapon_methods.GetDamage(self)
            function shot:HasReflected() return false end
            function shot:OnImpact(kind,other)
                result=result..'/hit/'..kind
                assert(kind=='Shield' and other==field or kind=='Unit' and other==protected_unit)
                local position=projectile_methods.GetCurrentTargetPosition(self)
                assert(Damage(source,position,other,amount,'Normal')==1)
                finished=true
            end
        end
        return weapon
    end})
end
)lua";

inline float Expected(const unitfire::Shot& q) {
    bool hit=index%5>=2 && index%7!=3 && index%7!=6;
    float absorbed=hit?(index%3+1)*.25f:0;
    return 80-q.amount*(1-absorbed)*1.5f*q.reduction;
}
} // namespace shieldlua
