#pragma once
#include "projlaunch_fixture.h"
#include <string>

namespace projmethods {
using namespace projlaunch;
constexpr char setup[]=R"(
shot=setmetatable({},{__index=methods})
source=setmetatable({},{__index=entities})
target={}
expired={}
local function none(...) assert(select('#',...)==0) end
local function xyz(x,y,z)
    if not x then note('nil') else note(x..','..y..','..z) end
end
local function bit(i,n) return math.floor(i/n)%2==1 end
function warpBeam(i)
    local dest={i*.125-9,4.125-(i%17)*.25,52-i%32}
    if i%3==0 then none(Warp(shot,dest))
    elseif i%3==1 then none(Warp(shot,dest,nil,99))
    else none(Warp(shot,dest,{0,.6,0,.8})) end
    assert(shot:SetVelocity(i*.25,-1.5,12-i%11)==shot)
end
function apply(i)
    local p=shot
    result=''
    assert(methods.SetScaleVelocity(expired,1)==nil)
    note(tostring(p:GetLauncher()==source))
    note(tostring(p:GetTrackingTarget()==target))
    local old=p:GetCurrentTargetPosition()
    if old then xyz(old[1],old[2],old[3]) else note('nil') end
    if i%3==0 then none(p:SetNewTarget(target))
    elseif i%3==1 then none(p:SetNewTargetGround({i*.25,-1.5,9})) end
    assert(p:TrackTarget(bit(i,2))==p)
    note(tostring(p:GetTrackingTarget()==target))
    local pos=p:GetCurrentTargetPosition()
    if pos then xyz(pos[1],pos[2],pos[3]) else note('nil') end
    assert(p:SetLifetime((i%31-9)*.25)==p)
    if i%5==0 then none(p:SetDamage())
    elseif i%5==1 then none(p:SetDamage(i))
    elseif i%5==2 then none(p:SetDamage(nil,4))
    elseif i%5==3 then none(p:SetDamage(-7,nil))
    else none(p:SetDamage(i,8,3)) end
    assert(p:SetMaxSpeed(2*i):SetAcceleration(-i*.25):SetTurnRate(.75)==p)
    local a=math.floor(i/5)%4
    if a==0 then assert(p:SetBallisticAcceleration()==p)
    elseif a==1 then assert(p:SetBallisticAcceleration(-11)==p)
    elseif a==2 then assert(p:SetBallisticAcceleration(7,6)==p)
    else assert(p:SetBallisticAcceleration(1,2,3)==p) end
    xyz(p:GetVelocity())
    note(p:GetCurrentSpeed())
    xyz(p:GetProjectileVelocity())
    if i%4==0 then assert(p:SetVelocity(i*.5)==p)
    elseif i%4==1 then assert(p:SetVelocity(i,2,3)==p)
    elseif i%4==2 then none(p:SetVelocityRandomUpVector())
    else assert(p:SetVelocity(3,2)==p) end
    xyz(p:GetProjectileVelocity())
    if bit(i,1) then assert(p:SetScaleVelocity(i)==p)
    else assert(p:SetScaleVelocity(.75,i,-.25)==p) end
    assert(p:SetLocalAngularVelocity(i,2,-1):SetCollision(bit(i,4))==p)
    if i%3~=1 then assert(p:SetCollideSurface(bit(i,8))==p) end
    if i%3~=0 then assert(p:SetCollideEntity(bit(i,16))==p) end
    assert(p:StayUnderwater(bit(i,32))==p)
    none(p:SetStayUpright(bit(i,64)))
    none(p:SetVelocityAlign(bit(i,128)))
    none(p:SetCollideFriendly(bit(i,256)))
    none(p:SetDestroyOnWater(bit(i,512)))
    assert(p:GetCollideFriendly()==bit(i,256))
    none(p:ChangeMaxZigZag(i*.25))
    none(p:ChangeZigZagFrequency(i*.5))
    none(p:ChangeDetonateAboveHeight(i))
    none(p:ChangeDetonateBelowHeight(-i))
    assert(p:CreateChildProjectile('missing')==nil)
    if i%7==0 then
        local c=p:CreateChildProjectile('SHOT')
        assert(type(c)=='table' and c~=p)
        note(tostring(methods.GetLauncher(c)==source))
    else
        local c
        if i%3==0 then
            local bones={-2,0,2,-1,"missing","-2",false}
            c=source:CreateProjectileAtBone('SHOT',bones[1+math.floor(i/9)%7])
        elseif i%7==1 then c=source:CreateProjectile('SHOT')
        elseif i%7==2 then c=source:CreateProjectile('SHOT',0,0,0,nil,nil,nil)
        elseif i%7==3 then c=source:CreateProjectile('SHOT',nil,3.5,-2,0,1,-2)
        elseif i%7==4 then c=source:CreateProjectile('SHOT',i*.25,'-2',4,1,2,-5)
        elseif i%7==5 then c=source:CreateProjectile('SHOT','2',nil,1,1)
        else c=source:CreateProjectile('SHOT',1,2,3,0,0,1,'extra') end
        assert(type(c)=='table' and c~=p and c~=source)
        note(tostring(methods.GetLauncher(c)==source))
    end
end
)";
inline void LaunchRanges(Sample& v) {
    if (v.index%5==1) return; // include all-zero directions
    floats::Random rng{v.seed};
    for (unsigned j=12;j<24;++j) v.attrs[j]=float(int(rng.Next()%65)-32)/16.f;
}
inline std::string Beam(U index) { return "warpBeam("+std::to_string(index)+")"; }
inline std::string Command(U index) { return "apply("+std::to_string(index)+")"; }
} // namespace projmethods