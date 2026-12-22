#pragma once
#include "listbox_fixture.h"
#include "customaiowners_fixture.h"

namespace customaidropdown {
using namespace customaiowners;
struct Case {
    U i;
    U Count(U id) const { return (i+3*id)%10; }
    std::string Name(U id,U at) const { return Item(i+id+at); }
    bool Highlight(U id) const { return i&(2u<<id); }
    bool Difficulty(U id) const { return i&(8u<<id); }
    int X(U id) const { return int(i%512)-47+int(40*id); }
    int Y(U id) const { return int(i%64)-20+int(29*id); }
    float Rotation(U id) const { return .25f*(id+i%3); }
    float Height() const { return 10.f+.25f*(i%11); }
    float Leading() const { return .125f*(i%9); }
};
inline void Highlight(U id) { std::printf(" !%u",id); }
inline void Box(int x0,int y0,int x1,int y1,float angle,int order) {
    std::printf(" %d,%d,%d,%d,%g#%d",x0,y0,x1,y1,double(angle),order);
}
inline void State(U visible,U active,U highlights,int selected,unsigned first,int diff) {
    std::printf(" %02x/%u/%u:%d,%u,%d",visible,active,highlights,selected,first,diff);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    typename Probe::Runtime vm;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Case t{i};
        Probe p(t,vm);
        p.Show(10);p.Show(11);
        p.Show(6);
        p.Trace();
        if (i%5==0) p.Show(6);
        if (i%5==1) p.Close();
        if (i%5>=2) p.Show(7);
        p.Trace();
        p.Pick(int((i/5)%12)-1);
        p.Trace();
        p.Close();
        p.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace customaidropdown