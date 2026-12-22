#pragma once
#include "customaiowners_fixture.h"

namespace customaistate {
using namespace customaiowners;
inline constexpr const char* names[]{
    "g_options","blocker","option_dropdown_bg","lb_option_dropdown",
    "option_scrollbar","option_scrollbar_up","option_scrollbar_down","option_scrollbar_down_end",
    "row","nested"
};
inline void Load(const char* alias,const char* name) { std::printf(" %s/%s",alias,name); }
inline void State(bool init,bool open,int diff,int w,int h,int x,int y) {
    std::printf(" %u%u %d %dx%d@%d,%d",U(init),U(open),diff,w,h,x,y);
}
inline void Controls(bool visible,bool active,int order,bool list,bool row,bool nested,U matches) {
    std::printf(" %u%u %d %u%u%u %02x",U(visible),U(active),order,U(list),U(row),U(nested),matches);
}
struct Case {
    U i;
    bool Visible() const { return i&1; }
    bool Active() const { return i&2; }
    bool Have(U j) const { return j<2 || j==3 || (i&(1u<<(j+2))); }
    int X() const { return i%5==3?int(0x7ffffff0u+i%16):int((i*37)%1800)-124; }
    int Y() const { return int((i*71)%1024)-50; }
};
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    Probe::Setup();
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        Probe p(Case{i});
        p.Trace();
        p.Initialize();
        p.Trace();
        p.Dump();
        p.Populate();
        std::puts("");
    }
    return 0;
}
} // namespace customaistate