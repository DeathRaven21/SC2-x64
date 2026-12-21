#pragma once
#include "float_fixture.h"
#include "aniresource_fixture.h"
#include <string>

namespace unitdeath {
using anires::Check;
using anires::U;
using floats::Bits;
inline void Show(U word) { std::printf("%x ",word); }
inline const char* stats[]={"Units_Killed","Units_MassValue_Lost","Units_EnergyValue_Lost",
                            "Enemies_Killed","Enemies_MassValue_Destroyed","Enemies_EnergyValue_Destroyed",
                            "Enemies_Commanders_Destroyed","Enemies_Experimentals_Destroyed","Experience_Earned"};
inline const char* roles[]={"victim","killer","carrier","child","child2"};
constexpr char script[]=R"(
result=""
function emit(s) result=result..s end
function role(id)
 return {id=id, OnAwardExperience=function(self,n,total) emit("X"..id..n.."/"..total) end}
end
victim,killer,carrier,child,child2=role("V"),role("K"),role("T"),role("A"),role("B")
function victim:CheckCanBeKilled(target) emit(target==self and "C" or "!") return ok end
function victim:OnHealthChanged(now,old) emit('H'..now..'/'..old) end
function victim:SetDead() emit("D") end
function carrier:OnAttachedKilled(other) emit("T"..other.id) end
function child:OnParentKilled(other) emit(self.id..other.id) end
child2.OnParentKilled=child.OnParentKilled
function victim:GetDeathAnimOverride(by,why)
 emit("G"..(by and by.id or "N")..why)
 return clip
end
function victim:OnKilled(by,why,ratio)
 emit("K"..(by and by.id or "N")..why..ratio)
end
)";
struct Sample {
    U n,killer,link,children;
    bool damage,noDamage,blocked;
    U mode;
    float hp,factor;
    bool dead,allow,command,experimental,building,enemy,attacker,transport,queue,animation,clips,loaded,base;
    float progress,x,z,ratio;
    const char* reason;
    std::string setup;
    explicit Sample(U k):n(k) {
        floats::Random rnd{k+0xa78911};
        U flags=rnd.Next();
        damage=k>=2048;noDamage=k%17==4;blocked=k%13==7;
        mode=(k/19)%3;
        hp=k%11==0?-20.f:k%13==1?0.f:float(k%120+1);
        const float factors[]={.25f,.5f,1.f,1.f,1.5f,0.f,-.5f};
        factor=factors[(k/11)%7];
        killer=k%4;link=(k/4)%5;children=rnd.Next()%3;
        dead=k%31==0;allow=flags&1;command=flags&2;experimental=flags&4;building=flags&8;
        enemy=flags&16;attacker=flags&32;transport=flags&64;queue=flags&128;animation=flags&256;
        clips=flags&512;loaded=flags&1024;base=flags&2048;
        if (!damage) mode=killer==3?0:2;
        progress=float((k/7)%9)*.125f;
        constexpr float positions[]={0,16,8,-.125f,16.125f};
        x=positions[rnd.Next()%5];z=positions[rnd.Next()%5];
        ratio=float(int(k%19)-4)*.25f;
        reason=k%3==0?"Damage":k%3==1?"WaterImpact":"";
        const char* values[]={"'Raw'","'PACK'","false","'missing'","nil","23","'other'"};
        setup=allow?"ok=true;":"ok=false;";
        setup+="clip=";setup+=values[rnd.Next()%7];
        if (k%19==0) setup+=";victim.OnKilled=false";
        if (k%23==1) setup+=";victim.CheckCanBeKilled=nil";
        if (k%29==2) setup+=";victim.GetDeathAnimOverride=false";
    }
};
inline U Category(const char* name) {
    if (!std::strcmp(name,"COMMAND")) return 0;
    Check(!std::strcmp(name,"EXPERIMENTAL"));return 1;
}
template<class Driver> int Cases(int argc,char** argv) {
    U limit=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<limit;++i) {
        Sample s(i);
        Show(i);
        Driver d(s);
        if (s.damage) {
            d.Hit(1,4,12.75f);
            d.Hit(2,8,17.125f);
            d.Hit(1,12,i%5==1?-2.5f:32.f);
            d.Hit(2,13,154.5f);
            d.Hit(1,38,1);
        } else {
            d.Kill();d.Kill();
        }
        d.Output();
    }
    return 0;
}
} // namespace unitdeath
