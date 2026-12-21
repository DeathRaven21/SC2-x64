#pragma once
#include "projlaunch_fixture.h"
#include <string>

namespace projlaunch {
inline constexpr char basic[]=R"(
weapon=setmetatable({},moho.weapon_methods)
assert(weapon.FireWeapon and weapon.GetBlueprint)
__blueprints={[1]={Name='gun'},[2]={Name='round'}}
function weapon:OnEnableWeapon(b) note(b and 'on' or 'off') end
function weapon:OnLostTarget() note('lost') end
function weapon:OnHaltFire() note('halt') end
function weapon:OnGotTarget() note('got') end
unit={}
function apply(i)
    result=''
    local w=weapon
    local a=i/8-17
    local b=i%23+1
    local enabled=i%2==0
    assert(not w:BeenDestroyed())
    assert(w:SetEnabled(enabled)==w and w:IsEnabled()==enabled)
    local label=enabled and 'turret_1' or 'unknown label with a long name'
    assert(w:SetFireControl(label,'top')=='top')
    assert(w:IsFireControl(label) and not w:IsFireControl('x'))
    local bone=i%8-1
    w:SetWeaponBone(bone)
    w:ChangeDamage(i%3==0 and '20.625' or a)
    w:ChangeDamageRadius(-a)
    w:ChangeDamageType(label)
    w:ChangeFiringTolerance(a*2)
    w:ChangeRateOfFire(b/8)
    w:ChangeMaxHeightDiff(i%3==1 and 'not numeric' or b)
    w:ChangeMinRadius(i%4)
    w:ChangeMaxRadius(b+8)
    w:SetStunChance(a*.5)
    w:SetStunDuration(b*.25)
    w:SetFiringRandomness(i%4==1 and false or a)
    w:SetCenterOffset({i%2,a,b})
    for _,x in ipairs({w:GetDamage(),w:GetDamageRadius(),w:GetCriticalChance(),
                      w:GetCriticalDamageMultiplier(),w:GetStunChance(),w:GetStunDuration(),
                      w:GetFiringRandomness(),w:GetFireClockPct()}) do note(tostring(x)) end
    note(w:GetBlueprint().Name)
    note(w:GetProjectileBlueprint().Name)
    w:SetFireTargetLayerCaps(enabled and 'Land' or 'Air')
    w:SetWeaponBone(-1)
    w:PlaySound('')
    w:PlaySound(label)
    w:ChangeProjectileBlueprint(enabled and 'newround' or '')
    w:SetTargetingPriorities(false)
    w:ResetTargetingPriorities()
    w:SetTargetingPriorities(enabled and {cat,cat,cat} or {cat})
    w:SetTargetingPriorities(false)
    assert(not w:WeaponHasTarget() and not w:CanFire() and w:GetCurrentTarget()==nil)
    w:SetTargetGround({11,2,17})
    note(w:WeaponHasTarget() and 'target' or 'none')
    local p=w:GetCurrentTargetPos()
    if p then note(p[1]..'/'..p[2]..'/'..p[3]) end
    note(w:CanFire() and 'fire' or 'skip')
    note(w:TargetIsDesiredTarget() and 'desired' or 'other')
    w:TransferTarget(w)
    w:ResetTarget()
    w:SetTargetEntity(unit)
    note(w:GetCurrentTarget()==unit and "unit" or "empty")
    w:ResetTarget()
    w:SetWeaponBone(bone)
end
)";
inline void SampleOutput(const char* damage,const char* control,U flags,U enabled,U aim,
                         U dirty,const char* result) {
    std::printf(" %s [%s] %u %u %d %u [%s]",damage,control,flags,enabled,int(aim),dirty,result);
}
template<class World> int Run(int argc,char** argv) {
    World world;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        world.Step(i,"apply("+std::to_string(i)+")");
        std::putchar('\n');
    }
    return 0;
}
} // namespace projlaunch