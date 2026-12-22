#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>

namespace platoonorders {
using U=std::uint32_t;
inline constexpr const char* init=R"lua(
cmd={}
function sample(i)
    local forms={'None','','nOnE','Line','DefaultFormation_QuiteLong',27,'noNeX'}
    p0:SetPlatoonFormationOverride(forms[1+math.mod(i,7)])
    if math.mod(i,3)==0 then p0:DisbandOnIdle(false) end
    local a,b,c,d=p0:GetPlatoonLifetimeStats()
    result=a..','..b..','..c..','..d
    assert(expired:GetPlatoonLifetimeStats()==nil)
    assert(expired:CalculatePlatoonThreat()==0 and expired:CalculatePlatoonThreatAroundPosition()==0)
    assert(expired:PlatoonCategoryCount()==0 and expired:PlatoonCategoryCountAroundPosition()==0)
    local kinds={'Air','Surface','Economy','All','air','SURFACE','eConomY','',23,'AntiAir'}
    local pos={0,250,0}
    local radii={0,5,-5,4.999,8,40,'5',0.125}
    local radius=radii[1+math.mod(i,8)]
    local kind=kinds[1+math.mod(i,10)]
    for _,cat in ipairs({all,odd,unused}) do
        result=result..'/'..p0:PlatoonCategoryCount(cat)..','..p0:PlatoonCategoryCountAroundPosition(cat,pos,radius)
        result=result..','..p0:CalculatePlatoonThreat(kind,cat)..','..p0:CalculatePlatoonThreatAroundPosition(kind,cat,pos,radius)
    end
    assert(p2:PlatoonCategoryCount(all)==0 and p2:CalculatePlatoonThreat(kind,all)==0)
    expired:ResetPlatoonStats()
    if math.mod(i,2)==0 then p0:ResetPlatoonStats() end
    assert(not p0:IsCommandsActive({}))
    assert(not p0:IsCommandsActive({expired,expired}))
    assert(p0:IsCommandsActive({expired,cmd,expired}) and p0:IsCommandsActive({cmd,expired}))
end
)lua";
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
struct Member {
    U flag,ordinal;
    int air,surface,economy;
    float x,y,z;
    Member(U i,U j) : flag((i/8+j*3)%11),ordinal(j*32+1),
        air((i%17==7 && j==1 ? 0x2000001:int(i*j*13)-125)),
        surface(int(i%31)*1000+int(j)),economy(-int(i+j)*9),
        x(float(j%4)),y(-250.f),z(j%2 ? 4.f:0.f) {}
};
struct Values {
    int a,b;
    float c,d;
    explicit Values(U i) : a(int(i)*20003-201),b(0x7000000-int(i)),
        c((float(i)-301)*0.0625f),d(float(i)*-0.25f) {}
};
inline void Show(U a,U b,U c,U d,U flag,const char* name,const std::string& result) {
    std::printf("%x %x %x %x %x [%s] %s\n",a,b,c,d,flag,name,result.c_str());
}
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    const U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) d.Trial(i);
    return 0;
}
} // namespace platoonorders
