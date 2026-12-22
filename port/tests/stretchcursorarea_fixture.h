#pragma once
#include "stretchcursor_fixture.h"

namespace stretchcursor {
struct BrushTrial {
    U i;
    U Mode() const { return i&3; }
    U Selection() const { return (i>>2)&7; }
    U Attackers() const { return (i>>5)&7; }
    bool Pad() const { return i&256; }
    bool A() const { return i&512; }
    bool X() const { return i&1024; }
    bool Shift() const { return i&2048; }
    unsigned char Trigger() const {
        constexpr unsigned char values[]{0,50,51,255};
        return values[(i%7)%4];
    }
    U Color() const { return i*1664525u+1013904223u; }
    bool Device() const { return i%9!=0; }
};
inline void Brush(int mode,bool visible,int held,U selected,U highlights,U painted,
                  std::array<U,4> color) {
    std::printf(" %d%d%d/%u/%u/%u",mode,visible,held,selected,highlights,painted);
    for (auto word:color) std::printf(" %08x",word);
}
template<class T> int Paint(int argc,char** argv) {
    auto n=argc>1?unsigned(std::atoi(argv[1])):4096;
    T test;
    for (unsigned i=0;i<n;++i) {
        std::printf("%u",i);
        BrushTrial t{i};
        test.Begin(t);
        test.Trace();
        test.Mode(t.Mode());
        test.Trace();
        test.Mode(t.Mode()==1?2:1);
        test.Trace();
        test.Mode(0);
        test.Trace();
        test.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace stretchcursor
