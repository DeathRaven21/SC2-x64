#pragma once
#include "float_fixture.h"
#include <initializer_list>
#include <string>

namespace aidebugcmd {
using U=std::uint32_t;
using floats::Bits;
inline void Emit(U v) { std::printf("%x,",v); }
inline constexpr char init[]=R"lua(
brain,other={},{}
result=''
local platoon={}
platoon.__index=platoon
function platoon:OnCreate(plan) result=result..'new:'..plan..';' end
function import(key) return {Platoon=platoon} end
for i=0,2 do
    local u={id=i}
    if i~=1 then function u:SetVeterancy(level)
        result=result..'v'..self.id..'='..level..';'
    end end
    _G['u'..i]=u
end
)lua";
inline constexpr const char* names[]={"CreatePlatoon","CreateSkirmishBase","AddEngineer",
    "AI_PrintResourceManagerData","SetVeterancyLevel","DumpNetData"};
struct Sample {
    U i;
    const char* BaseName() const { return i%2 ? "COMMAND BASE FIRST":"Beta"; }
    const char* X() const { return i%3 ? "-3.25":"13tail"; }
    const char* Z() const { return i%5 ? "4.25":"-0.001"; }
    const char* Task() const {
        static const char* types[]={"Hunt","LandAttack","wait","EngineerPatrol","NavalHunt"};
        return types[i%5];
    }
    const char* Level() const {
        static const char* values[]={"5"," -123suffix","123.4","bad","16777217","0","-29"};
        return values[i%7];
    }
};
using Args=std::initializer_list<const char*>;
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<n;++i) {
        Driver d(Sample{i});
        for (U j=0;j<5;++j) d.Command(j,{});
        d.Command(4,{names[4],d.sample.Level()});
        d.Command(1,{names[1],d.sample.BaseName(),d.sample.X(),d.sample.Z()});
        if (i%4==0) d.Command(1,{names[1],d.sample.BaseName(),"9","10"});
        d.Command(2,{names[2],d.sample.BaseName()});
        d.Command(0,{names[0],d.sample.Task()});
        if (i%4==1) d.Command(3,{names[3]});
        d.Trace();
    }
    return 0;
}
} // namespace aidebugcmd
