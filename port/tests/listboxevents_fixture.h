#pragma once
#include "listbox_fixture.h"

namespace listboxevents {
using namespace listbox;
struct Input {
    U type,key;
    float y;
    int wheel;
};
inline bool Action(const char* name,const char* argument,U key,int selected,int hover,U first) {
    std::printf(" %s[%s]@",name,argument);
    State(selected,first,hover);
    return (std::strlen(argument)+key)%2;
}
inline void Update(bool handled,int selected,int hover,U first) {
    std::printf(" %u",U(handled));
    State(selected,first,hover);
}
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    Probe::Setup();
    floats::Random random{0xb1d1d0};
    for (U i=0;i<trials;++i) {
        Case t{i};
        Probe list(t);
        std::printf("%u",i);
        constexpr U types[]{1,2,3,4,5,6,7,8,9,10,11,11,11,11,12,23};
        constexpr U keys[]{0x138,0x139,0x13a,0x13b,0x13d,0x13f,0x170,0x171,0x135,0x140,0x13c};
        for (U j=0;j<24;++j) {
            U r=random.Next();
            Input e{types[(i+j)%16],keys[r%11],float(t.Top())+float(int(r%1024)-52)*.25f,int(r%3)-1};
            list.Send(e);
        }
        std::puts("");
    }
    return 0;
}
} // namespace listboxevents