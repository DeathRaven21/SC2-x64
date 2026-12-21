#include "orig32.h"
#include "../primitive_fixture.h"

namespace primitives {
using U=uint32_t;
struct Box { Vector3 center,axis[3],extent; };
void Test(const Sample<Box>& s,U index) {
    const U point=P(&s.sphere.center),box=P(&s.box),v0=P(&s.velocity0),v1=P(&s.velocity1);
    Box copy{};
    Check(Call(0x706390,{0,P(&copy)},{P(&s.box.center),P(s.box.axis),P(&s.box.extent)})==P(&copy));
    Print(copy);
    Print(Call(0xd9c0a0,{},{point,box})&255);
    Print(CallF(0x543cd0,{},{Bits(s.time)}));
    U query[15]{},p=P(query);
    Check(Call(0xd997e0,{0,p},{point,box})==p && query[0]==0x130b324);
    Check(Call(0xd99820,{0,p})==point && Call(0xd99840,{0,p})==box);
    Check(Call(0xda3040,{0,p})==p+0x10 && Call(0xda3060,{0,p})==p+0x1c);
    Check(!(Call(0xda3080,{0,p})&255) && !(Call(0xda30a0,{0,p})&255));
    Print(query[1]);
    Print(query[2]);
    Print(CallF(0xda3020,{0,p}));
    Print(CallF(0xda3000,{0,p}));
    Print(CallF(0xd99ad0,{0,p}));
    Print(CallF(0xd99980,{0,p}));
    Call(0xda2fb0,{0,p},{Bits(s.time*.0025f)});
    Print(CallF(0xda3000,{0,p}));
    Print(query[12]);
    for (U fn:{0xd99860,0xd999b0,0xda2ed0,0xda2f50})
        Print(CallF(fn,{0,p},{Bits(s.time),v0,v1}));
    if (index%7==0) query[1]=index%13;
    for (U fn:{0xda2910,0xda2bf0}) {
        Print(CallF(fn,{0,p},{Bits(-.5f),Bits(2.5f),v0,v1}));
        Print(CallF(0xda3020,{0,p}));
    }
    for (int i=4;i<10;++i) Print(query[i]);
    Check(Call(0xd9a1c0,{0,p},{0})==p && query[0]==0x130b404);
    Check(Call(0xda41a0,{0,p},{0})==p);
}
} // namespace primitives

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return primitives::Run<primitives::Box>(argc,argv,primitives::Test);
}
