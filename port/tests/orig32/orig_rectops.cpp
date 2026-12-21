#include "orig32.h"
#include "../float_fixture.h"
#include <utility>

namespace rectops {
using namespace floats;
using U=uint32_t;
struct I { int x0,y0,x1,y1; };
struct F { float x0,y0,x1,y1; };
static void Integer(I a,I b,int x,int y,int factor) {
    std::printf("%u%u%u ",Call(0x523f10,{0,U(x),U(y)},{P(&a)})&255,
        Call(0x523f40,{P(&a),0,0,0,P(&b)})&255,Call(0x523f80,{P(&a),P(&b)})&255);
    Print(Call(0x524000,{0,P(&a)}));Print(Call(0x524010,{0,P(&a)}));
    I c=a;
    Call(0x523e70,{P(&c),P(&b)});Print(c);
    c=a;Call(0x523e90,{P(&c),P(&b)});Print(c);
    c=a;Call(0x523eb0,{0,P(&c),0,0,U(factor)});Print(c);
    c=a;Call(0x523ee0,{P(&c),U(factor)});Print(c);
}
static void Float(F a,F b,float x,float y,float factor) {
    Regs r{P(&a),P(&b)};
    r.xmm0=Bits(x);
    std::printf("%u%u%u%u ",Call(0x523cd0,r,{Bits(y)})&255,
        Call(0x523d10,r)&255,Call(0x523d70,r)&255,Call(0x523dd0,r)&255);
    Print(CallSSE(0x523e50,r));Print(CallSSE(0x523e60,r));
    F c=a;
    r.eax=P(&c);r.xmm0=Bits(factor);
    Call(0x523bc0,r);Print(c);
    c=a;Call(0x523c00,r);Print(c);
    c=a;Call(0x523c40,r,{Bits(factor)});Print(c);
    c=a;Call(0x523c90,r);Print(c);
}
} // namespace rectops
#include "../rectops_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return rectops::Run(argc>1?std::atoi(argv[1]):16384);
}
