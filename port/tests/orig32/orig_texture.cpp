#include "orig32.h"
#include "../texture_fixture.h"

static_assert(sizeof(TextureLock)==16);
static void Apply(const Rect2i& rect,U flags,U n,U stage,bool byRecord) {
    U device[0x13c/4]{0x13a71d4};
    device[0x9c/4]=P(&d9);
    device[0xd4/4]=P(&d10);
    *reinterpret_cast<U*>(0x18f3238)=P(device);
    U t9[0x64/4]{0x13a7794},t10[0x74/4]{0x13a7ca0};
    TextureLock slots[8]{};
    t9[0x38/4]=1;
    t9[0x58/4]=P(&tex9);
    t10[0x44/4]=desc.MipLevels;
    t10[0x58/4]=P(&tex10);
    t10[0x6c/4]=P(slots);
    Regs a{0,P(t9)}, b{0,P(t10)};
    floats::Print(reinterpret_cast<U*>(Call(0xbab440,a))[0x34/4]);
    floats::Print(reinterpret_cast<U*>(Call(0xbb82c0,b))[0x40/4]);
    TextureLock x{},y{};
    Call(0xbab480,a,{P(&x),n,P(&rect),flags});
    Call(0xbb82d0,b,{P(&y),n,P(&rect),flags});
    Print(x); Print(y); Print(slots[n]);
    std::printf("%d,%u",t9[0x5c/4],t9[0x60/4]);
    bool u=(byRecord ? Call(0xbab560,a,{x.flags,x.level,x.pitch,P(x.pixels)}) : Call(0xbab570,a,{n})) & 255;
    bool v=(byRecord ? Call(0xbb83a0,b,{y.flags,y.level,y.pitch,P(y.pixels)}) : Call(0xbb83b0,b,{n})) & 255;
    std::printf("%d%d%d,%u",u,v,t9[0x5c/4],t9[0x60/4]);
    Print(slots[n]);
    Call(0xbab720,a,{stage});
    Call(0xbb8520,b,{stage});
    *reinterpret_cast<U*>(0x18f3238)=0;
}
#include "../texture_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 100);
}
