#pragma once
#include "projlaunch_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace projlaunch {
constexpr const char* beamSetup=R"lua(
unit={}
weapon={}
primary={}
replacement={}
result=''
local function mark(s) result=result..s end
beam=setmetatable({},moho.CollisionBeamEntity)
function beam:OnCreate(t)
    mark((self==t and 'C' or 'c')..(self:IsEnabled() and '1' or '0'))
    assert(self:GetLauncher()==unit)
end
function beam:OnDisable() mark(self:IsEnabled() and 'D' or 'd') end
function beam:OnEnable() mark(self:IsEnabled() and 'E' or 'e') end
function beam:OnImpact(kind,other) mark('I'..kind..(other==first and '1' or other==second and '2' or '.')) end
first={}
second={}
function first:OnCollisionCheckWeapon(w)
    assert(w==weapon)
    mark('a')
    return allow
end
function second:OnCollisionCheckWeapon(w)
    assert(w==weapon)
    mark('b')
    return secondAllows
end
function probe(i)
    local mode=math.mod(i,8)
    local function check(self,w)
        assert(w==weapon)
        mark(self==first and 'p' or 'q')
        if mode==0 then return nil,true end
        if mode==1 then return false,true end
        if mode==2 then return 0,false end
        if mode==3 then return '' end
        if mode==4 then return {} end
        if mode==5 then return end
    end
    if mode==6 then check=false end
    if mode==7 then check=nil end
    first.OnCollisionCheckWeapon=check
    second.OnCollisionCheckWeapon=check
end
function run(i)
    allow=math.mod(i,4)~=1
    secondAllows=math.mod(i,11)~=2
    local args={Weapon=weapon}
    if math.mod(i,5)~=0 then
        args.BeamBone=math.mod(i,3)-1
        args.OtherBone=math.mod(i,4)==2 and '-2' or -1
        args.CollisionCheckInterval=math.mod(i,6)+.25
        args.HitsPerCheck=math.mod(i,4)
        args.Spread=math.mod(i,3)+.25
    end
    assert(beam:__init(args)==beam and beam:GetLauncher()==unit)
    assert(beam:IsEnabled())
    assert(IsCollisionBeam(beam)==beam and IsCollisionBeam(unit)==nil)
    assert(select('#',IsCollisionBeam(unit))==1)
    local mode=math.mod(i,7)
    if mode~=0 then
        if mode==1 then assert(beam:SetBeamFx(primary)==nil)
        elseif mode==2 then beam:SetBeamFx(primary,false)
        elseif mode==3 then beam:SetBeamFx(primary,nil)
        else
            beam:SetBeamFx(primary,true)
            if mode==4 then beam:SetBeamFx(primary,false)
            elseif mode==5 then beam:SetBeamFx(replacement,0)
            else beam:SetBeamFx(replacement,'') end
        end
    end
    local ret=beam:Disable()
    assert(ret==nil and not beam:IsEnabled())
    beam:Disable()
    if math.mod(i,7)~=3 then
        beam:Enable()
        beam:Enable()
        assert(beam:IsEnabled())
    end
end
)lua";
struct BeamPlan {
    U index,seed;
    float maximum,range,origin[3],rotation[4];
    std::string script,probe;
    bool Obstacles() const { return index%6>=2; }
    bool Penetrate() const { return (index/4)%2; }
    gpg::Sphere Body(U i) const {
        float distance=i?3.5f:6.75f;
        if ((index/12)%2) distance=i?6.75f:3.5f;
        if (index%9==4) distance=5.5f;
        return {{origin[0],origin[1],origin[2]+distance},1.375f};
    }
    explicit BeamPlan(U i):index(i),seed(581+i*7919),maximum(i%3?0.f:float(1+i%27)),
        range(float(3+i%18)+.25f),origin{16.f,float(i%8)+.125f,4.f},rotation{1,0,0,0},
        script("run("+std::to_string(i)+")"),probe("probe("+std::to_string(i)+")") {
        constexpr float angles[][4]={
            {1,0,0,0},{.8f,.6f,0,0},{.8f,-.6f,0,0},{.8f,0,.6f,0},
            {.6f,.8f,0,0},{.5f,.5f,.5f,.5f},{.96f,.28f,0,0},{.96f,.2f,.1f,-.1f}
        };
        if (!Obstacles() || i%2) std::memcpy(rotation,angles[(i/3)%8],sizeof(rotation));
    }
};
template<class Driver> int BeamCases(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):16;
    for (int i=0;i<count;++i) {
        Driver test;
        test.Step(BeamPlan(U(i)));
        std::putchar('\n');
    }
    return 0;
}
} // namespace projlaunch
