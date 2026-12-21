#include "frustum.h"
#include "../drawcull_fixture.h"

namespace drawcull {
using namespace planes32;
void Test(const Input& t) {
    Frustum f;
    f.planes.InsertRange(f.planes.mStart,t.planes,t.planes+t.count);
    f.Rebuild();
    Print(Call(0x49a820,{0,P(&f),0,0,0,P(&t.center)})&255);
    Print(Call(0x49aa80,{P(&t.sphere),0,P(&f)})&255);
    Print(Call(0x49aaf0,{P(&f),0,0,0,P(&t.motion),P(&t.sphere)})&255);
    Print(Call(0x49ac00,{P(&t.box),P(&f)})&255);
    U mask=t.mask;
    Print(Call(0x49ac90,{P(&t.box),0,0,0,P(&f)},{P(&mask)})&255);
    Print(mask);
    Print(Call(0x49adc0,{P(&t.box),0,0,0,0,P(&f)},{t.mask})&255);
    Ray r{t.origin,t.direction,t.minimum,t.maximum};
    float times[2]{101,-102};
    for (U function:{0x49ae70u,0x49b090u}) {
        Vector3 point{};
        if (Call(function,{P(&f),0,0,0,P(&r)},{P(&point),P(times)})!=P(&point)) std::abort();
        Print(point);
        Print(times);
    }
    Print(Call(0x49b2a0,{P(&r),P(&f)})&255);
    Print(Call(0x49b3e0,{P(&r),P(&f)})&255);
    Print(Call(0x49b550,{0,P(&r),P(&t.box)})&255);
    Print(r);
}
} // namespace drawcull

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x10671e0);
    Call(0x10646c0);
    Call(0x1064700);
    Call(0x10646e0);
    return drawcull::Run(argc,argv);
}
