#pragma once
#include "customaiowners_fixture.h"

namespace customairange {
using namespace customaiowners;
struct Case {
    U i;
    bool Preset() const { return (i%13)&1; }
    U Part() const { return i%4; }
    bool Active() const { return i&4; }
    bool RequireActive() const { return i&8; }
    bool Reload() const { return (i/16)%3==0; }
    U Mode() const { return (i/48)%7; }
    float Low() const { return Mode()==2?2.f:Mode()==4?-3.875f:Mode()==6?-.5f:0.f; }
    float High() const { return Mode()==3?0.f:Mode()==5?.1f:Mode()==6?1.5f:1.f; }
    float Current() const {
        constexpr U special[]{0u,0x80000000u,0x3f800000u,0x3f7fffffu,0x3f000000u,
                              0x7f800000u,0xff800000u,0x7fc12345u,0x7fb12345u,0x7f7fffffu,
                              0x3ba3d709u,0x3ba3d70au,0x3ba3d70bu,1u,0x80000001u};
        if ((i/16)%3==2) return floats::FromBits(special[(i/48)%15]);
        return float(int((i*89u)%1201u)-100)*.001f;
    }
    std::string Change() const { return (i&1)?Item(i):"custom preset selected"; }
    std::string Request() const { return (i&2)?"theme":"other"; }
};
inline void Dump(float fill,float range,const std::string& label,const std::string& state,const std::string& caption) {
    Word(floats::Bits(fill));Word(floats::Bits(range));
    Text(label);Text(state);Text(caption);
    std::puts("");
}
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    Probe::Setup();
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        Probe p(Case{i});
        p.Invoke();
        p.Trace();
    }
    return 0;
}
} // namespace customairange