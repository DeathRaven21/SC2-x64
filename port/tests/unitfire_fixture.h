#pragma once
#include "unitspawn_fixture.h"

namespace unitfire {
using namespace unitspawn;
inline constexpr char battleScript[]=R"(
other_brain={UnitAddedToArmy=brain.UnitAddedToArmy}
local module=import
local shell={}
shell.__index=shell
setmetatable(shell,{__call=function(cls) return setmetatable({},cls) end})
function import(path)
    if path=='/shot.lua' then return {TypeClass=shell} end
    return module(path)
end
local function note(s) result=result..'/'..s end
function unit:OnAttackerSetDesiredTarget(other)
    note('desired')
    aim=other
end
function unit:OnDamage(by,amount,offset,why)
    assert(by==source and self==aim)
    note('damage/'..amount..'/'..why)
    unit_methods.TakeDamage(self,by,amount,why)
    damaged=true
end
function unit:OnHealthChanged(next,prev) note('hp/'..next..'/'..prev) end
function unit:GetWeaponClass(key)
    return setmetatable({},{__call=function(_,owner)
        local w={owner=owner}
        function w:OnCreate() note('created/'..key) end
        function w:OnGotTarget() note('target/'..key) end
        function w:OnFire()
            source=self.owner
            note('fired/'..key)
            local p=weapon_methods.CreateProjectile(self,-1)
            assert(projectile_methods.GetLauncher(p)==source)
            local damage=weapon_methods.GetDamage(self)
            function p:OnImpact(kind,other)
                note('hit/'..kind)
                assert(other==aim and other~=nil)
                local position=projectile_methods.GetCurrentTargetPosition(self)
                local from=projectile_methods.GetLauncher(self)
                assert(Damage(from,position,other,damage,'Normal')==1)
                finished=true
            end
        end
        return w
    end})
end
function ready()
    result=''
    source=nil
    aim=nil
    finished=false
    damaged=false
end
)";
struct Shot {
    float x,z,goal,speed,amount,reduction;
    unsigned shape;
    bool enemy;
    explicit Shot(U n) : x(4.f+float(n%41)*.5f),z(4.f+float((n/11)%13)*.5f),
        goal(z+4.f+float((n*3)%23)*.25f),speed(24.f+float(n%25)),amount(3.f+float(n%31)),
        reduction(n%5==1?.5f:1.f),shape(n%2+1),enemy(n%4!=2) {}
    float Remaining() const { return 80-amount*1.5f*reduction; }
};
} // namespace unitfire