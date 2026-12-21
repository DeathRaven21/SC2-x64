#pragma once
#include "float_fixture.h"
#include <initializer_list>

namespace projlaunch {
using U=std::uint32_t;
using floats::Bits;
inline void Show(U x) { std::printf(" %08x",x); }
inline void Poses(const void* state,U words) {
    const char* bytes=static_cast<const char*>(state);
    for (U j=0;j<words;++j) {
        U value;
        std::memcpy(&value,bytes+j*4,4);
        Show(value);
    }
}
inline constexpr char script[]=R"(
local proto={}
proto.__index=proto
function proto:OnPreCreate() note('pre') end
function proto:OnLayerChange(next,previous) note(next..'/'..previous) end
function proto:OnCreate(water) note(water and 'wet' or 'dry') end
setmetatable(proto,{__call=function(cls) note('spawn') return setmetatable({},cls) end})
function import(path) return {TypeClass=proto,Projectile=proto} end
)";
struct Sample {
    U index,seed,tick,army,launcher,kind,layer;
    float pose[7],origin[3],prev[3],goal[3],gravity[3],scale[5],damage,radius;
    float attrs[31]{};
    int lo,hi;
    bool flags[14]{};
    bool water,follow,friendly,mobile;
    float ahead=0;
    const char* type;
    explicit Sample(U t) : index(t) {
        floats::Random rng{t+0x789ed0u};
        auto real=[&](U n=256) { return int(rng.Next()%(2*n+1))*0.0625f-float(n)*.0625f; };
        seed=rng.Next();tick=t*17;
        army=t%3;
        launcher=(t/3)%4;
        kind=t%4;
        layer=1u<<((t/4)%5);
        water=t&2;
        follow=t%5!=1;
        friendly=t&8;
        mobile=t&16;
        type=(t&4)?"Long impact damage type":"Normal";
        for (U i=0;i<4;++i) pose[i]=real(16);
        for (U i=0;i<3;++i) {
            pose[i+4]=12+real(128);origin[i]=10+real(80);
            prev[i]=origin[i]+real(8);goal[i]=15+real(110);
            gravity[i]=real(160);
        }
        pose[5]=(t%9==0)?5.25f:real(128);
        for (auto& s:scale) s=real(40);
        damage=real(256);
        radius=real(80);
        for (int i:{2,4,6,8,10,24}) {
            attrs[i]=real(256);
            attrs[i+1]=(t%17==0)?0.f:real(64);
        }
        if (t%13==0) attrs[4]=.25f,attrs[5]=0.f;
        attrs[30]=real(16);
        lo=int(t%3);
        hi=lo+int(t%7);
        for (auto& b:flags) b=rng.Next()&1;
        flags[1]=(t%3)!=0;
        if (mobile) ahead=1.25f;
    }
};
template<class D> int Cases(int argc,char** argv) {
    D d;
    U n=argc>1?U(std::strtoul(argv[1],nullptr,10)):1024;
    for (U t=0;t<n;++t) {
        std::printf("%u",t);
        d.Step(Sample(t));
        std::puts("");
    }
    return 0;
}
} // namespace projlaunch
