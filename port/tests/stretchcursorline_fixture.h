#pragma once
#include "stretchcursor_fixture.h"

namespace stretchcursor {
struct LineTrial {
    U i;
    bool Target() const { return i%4<2; }
    bool Overlay() const { return i%4==2; }
    bool Fading() const { return i%19==0; }
    bool HasConnector() const { return i%37!=0; }
    bool Enabled() const { return i%5==0; }
    bool Child() const { return i&16; }
    int X() const { return int(i*13%263)-121; }
    int Y() const { return int(i*7%271)-117; }
    int Width() const { return 8+int(i%17); }
    int Height() const { return 13+int(i%13); }
    int Span() const { return (i%11?-1:1)*(7+int(i%13)); }
    int Thickness() const { return 2+int(i%11); }
    float DX() const { return (i&1)?float(int(i*19%193)-99)+.25f:float(i%5); }
    float DY() const { return (i&1)?float(int(i*23%173)-79)-.75f:float(i%3); }
    float Speed() const { return float(int(i%5)-2)*.25f; }
    float U0() const { return float(i%7)*.0625f; }
    float U1() const { return 1.f+float(i%11)*.125f; }
};
inline void LineState(bool show,bool child,bool tiled,int x,int y,int left,int top,int right,int bottom,
                      U angle,U scrollX,U scrollY,std::array<U,4> uv) {
    std::printf(" %d%d%d/%d,%d/%d,%d,%d,%d/%08x/%08x,%08x",
                show,child,tiled,x,y,left,top,right,bottom,angle,scrollX,scrollY);
    for (auto n:uv) std::printf("/%08x",n);
}
template<class T> int Lines(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):4096;
    T sample;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        LineTrial t{i};
        sample.Begin(t);
        sample.Step(t.X()+t.DX(),t.Y()+t.DY());
        sample.Step(t.X(),t.Y());
        sample.Step(640.25f-t.X(),360.75f-t.Y());
        sample.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace stretchcursor
