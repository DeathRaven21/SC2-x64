#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <array>

namespace unitpasses {
using floats::Print;
using U=unsigned;
struct Entry {
    bool blueprint,after,clip,animated;
    U setCount,lights,belowAbove;
    int set;
    U color1,color2;
};
struct Case {
    std::array<Entry,10> entries;
    U count,layers,mask;
    bool clip,depth;
    gpg::Matrix4 vp;
};
inline void Begin(const gpg::Matrix4& vp) { Print(vp); }
inline void Color(const gpg::Vector4& v) { Print(v); }
inline void Clip(bool active) { Print(active?3u:4u); }
inline void Submit(U group,U slot,U lights,bool animated) {
    Print(group); Print(slot); Print(lights); Print(U(animated));
}

template<class Test>
int Run(int n) {
    floats::Random random{0xbda1031};
    for (U j=0;j<U(n);++j) {
        Case c{};
        c.count=random.Next()%11;
        c.depth=j&1;
        c.clip=j&2;
        c.layers=(j>>2)&3;
        c.mask=(j>>4)&3;
        for (auto& row:c.vp.row) for (auto& x:row) x=random.Value();
        for (auto& g:c.entries) {
            auto bits=random.Next();
            g.blueprint=(bits&3)!=0;
            g.after=bits&4;
            g.clip=bits&8;
            g.animated=bits&16;
            g.belowAbove=(bits>>5)&3;
            g.lights=(bits>>7)%3;
            g.setCount=1+random.Next()%7;
            g.set=int(random.Next()%15)-4;
            g.color1=random.Next();
            g.color2=random.Next();
        }
        std::printf("%u ",j);
        Test{}.Draw(c);
        std::puts("");
    }
    return 0;
}
} // namespace unitpasses
