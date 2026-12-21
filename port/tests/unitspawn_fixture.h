#pragma once
#include "addweapon_script.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace unitspawn {
using U=std::uint32_t;
inline void Show(U n) { std::printf("%x,",n); }
inline U Raw(float n) { U word;std::memcpy(&word,&n,4);return word; }
inline U index=0;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"unitspawn trial %u line %d\n",index,line);std::abort(); }
}
constexpr const char* names[]={"SILO","REBUILDER","CAPTURE","PODSTAGINGPLATFORM","AIRSTAGINGPLATFORM",
                              "TELEPORTATION","TELEPORTATIONTERMINUS","POD","COMMAND","AIR","NAVAL","ENGINEER","GRIDBASEDMOTION","FACTORY"};
inline U Key(const char* name) {
    for (U i=0;i<14;++i) if (!std::strcmp(names[i],name)) return i;
    return 31;
}
constexpr auto script=R"lua(
unit.__index=unit
setmetatable(unit,{__call=function(proto) return setmetatable({},proto) end})
function unit:OnPreCreate() result=result..'P' end
function unit:OnCreate() result=result..'C' end
function unit:OnStartBeingBuilt(_,layer) result=result..'B'..layer end
function unit:OnStopBeingBuilt(_,layer) result=result..'S'..layer end
function unit:OnMotionVertEventChange(n,old) result=result..'V'..n..old end
brain={}
function brain:UnitAddedToArmy(u) result=result..'A' end
function import(name)
 if name=='/lua/common/armordefinition.lua' then return {armordefinition={{'Default','Normal 1.5'}}} end
 return {TypeClass=unit,Unit=unit,Navigator={__index={}}}
end
)lua";
struct Sample {
    U type,shape,mask,layer,count,wait,manual;
    float rate,seconds,x,y,z,cap;
    bool preserve,service;
    bool build,carrier,dummy,instant,tree,costume;
    explicit Sample(U n) {
        auto seed=U(n*0x3c6ef35f+0x9e3779b1);
        auto next=[&](){seed=seed*1664525u+1013904223u;return seed>>9;};
        tree=n&1;costume=n&2;
        type=n%11;shape=n%3;mask=n?next()&8191:0;layer=n%3?1u<<(n%5):0;
        build=n&&(next()&3)==0;carrier=n&&(next()&3)==0;dummy=n&&(next()&1);
        instant=n==0 || (next()&1);preserve=next()&1;service=next()&1;
        cap=float(next()%2);
        x=2.f+(next()%96)*.25f;y=float(next()%12);z=2.f+(next()%96)*.25f;
        count=n?next()%4:0;wait=next();manual=next();rate=1.25f;seconds=.3f;
    }
};
constexpr const char* stats[]={"Units_BeingBuilt","Units_Active","Units_History"};
template<class Engine> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    Engine run;
    for (index=0;index<count;++index) {
        std::printf("%u ",index);
        run.Test(Sample(index));
    }
    return 0;
}
} // namespace unitspawn
