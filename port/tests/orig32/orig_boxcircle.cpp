#include "orig32.h"
#include "../boxcircle_fixture.h"

namespace primitives {
using U=uint32_t;
struct Pt { float x,y; };
struct Box { Pt center,axis[2]; float extent[2]; };
struct Circle { Pt center; float radius; };
void Test(const Box& b,const Circle& c,Pt v,Pt w,float time,U index) {
    const U point=P(&c.center),box=P(&b),v0=P(&v),v1=P(&w);
    Print(CallF(0x730170,{0,v0},{v1}));
    U query[13]{},p=P(query);
    Check(Call(0xdd6240,{0,p},{point,box})==p && query[0]==0x130b7c0);
    Check(Call(0xdd6280,{0,p})==point && Call(0xdd62a0,{0,p})==box);
    Check(Call(0xda2800,{0,p})==p+0x10 && Call(0xda2820,{0,p})==p+0x18);
    Check(!(Call(0xda2840,{0,p})&255) && !(Call(0xda2860,{0,p})&255));
    Print(query[1]);
    Print(query[2]);
    Print(CallF(0xda27e0,{0,p}));
    Print(CallF(0xda27c0,{0,p}));
    Print(CallF(0xdd6530,{0,p}));
    Print(CallF(0xdd63e0,{0,p}));
    Call(0xda2770,{0,p},{Bits(time*.0025f)});
    Print(CallF(0xda27c0,{0,p}));
    Print(query[10]);
    for (U fn:{0xdd62c0,0xdd6410,0xda2690,0xda2710})
        Print(CallF(fn,{0,p},{Bits(time),v0,v1}));
    if (index%7==0) query[1]=index%13;
    for (U fn:{0xda20d0,0xda23b0}) {
        Print(CallF(fn,{0,p},{Bits(-.5f),Bits(2.5f),v0,v1}));
        Print(CallF(0xda27e0,{0,p}));
    }
    for (int i=4;i<8;++i) Print(query[i]);
    Check(Call(0xdd6c00,{0,p},{0})==p && query[0]==0x130b3dc);
    Check(Call(0xda4170,{0,p},{0})==p);
    U hit[7]{};
    p=P(hit);
    Check(Call(0xdaa050,{0,p},{box,P(&c)})==p && hit[0]==0x130b534);
    Check(Call(0xdaa0d0,{0,p})==box && Call(0xdaa0f0,{0,p})==P(&c));
    Print(Call(0xdaa110,{0,p})&255);
    Print(CallF(0xd99440,{0,p}));
    Print(Call(0xd99460,{0,p}));
    for (auto flip:{false,true}) {
        const U found=Call(0xdaa1c0,{0,p},{Bits(time),flip ? v0 : v1,flip ? v1 : v0})&255;
        Print(found); Print(hit[1]); Print(hit[2]);
        Check(Call(0xdaa5f0,{0,p})==p+0x14);
        if (found) { Print(hit[5]); Print(hit[6]); }
    }
    Check(Call(0xdaba20,{0,p},{0})==p && hit[0]==0x130b2b4);
    Check(Call(0xd99480,{0,p})==p);
    for (U f:{0xd99400,0xd99420}) Check(!(Call(f,{0,p},{Bits(time),v0,v1})&255));
    for (U f:{0xd99410,0xd99430}) Check(!(Call(f,{0,p})&255));
    Check(Call(0xd99720,{0,p},{0})==p);
}
} // namespace primitives

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace primitives;
    return Planar<Box,Circle,Pt>(argc,argv,Test);
}
