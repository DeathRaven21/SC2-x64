#include "orig32.h"
#include "../primitive_fixture.h"

namespace primitives {
using U=uint32_t;
struct Box { Vector3 center,axis[3],extent; };
struct Segment { Vector3 center,direction; float extent; };

void Test(const Sample<Box>& s,U index) {
    Segment segment{};
    const U point=P(&s.sphere.center),line=P(&segment),v0=P(&s.velocity0),v1=P(&s.velocity1);
    Check(Call(0x651980,{P(&s.end),P(&s.start),0,0,line})==line);
    if (index%3==0) segment={s.box.center,s.box.axis[1],s.box.extent.y};
    U query[15]{},p=P(query);
    Check(Call(0xda5050,{0,p},{point,line})==p && query[0]==0x130b4a8);
    Check(Call(0xda5090,{0,p})==point && Call(0xda50b0,{0,p})==line);
    Print(float(CallF(0xda5340,{0,p})));
    Print(CallF(0xda51f0,{0,p}));
    for (U fn:{0xda50d0,0xda5220})
        Print(CallF(fn,{0,p},{Bits(s.time),v0,v1}));
    for (U fn:{0xda2910,0xda2bf0}) {
        Print(CallF(fn,{0,p},{Bits(-.5f),Bits(2.5f),v0,v1}));
        Print(CallF(0xda3020,{0,p}));
    }
    for (int i=4;i<10;++i) Print(query[i]);
    Call(0x78cc40,{0,p});
    Check(query[0]==0x130b404);
}
} // namespace primitives

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return primitives::Run<primitives::Box>(argc,argv,primitives::Test);
}
