#include "orig32.h"
#include "../frame_fixture.h"

static void Apply(const Viewport& input, Viewport& a, Viewport& b, CursorContext::Point p, bool visible, U flags) {
    U dev9[0xe4/4]{0x13a71d4}, dev10[0x13c/4]{0x13a79b4};
    dev9[0x9c/4]=P(&d9);
    dev9[0xa4/4]=P(&query);
    dev10[0xd4/4]=P(&d10);
    dev10[0xbc/4]=P(chains.data());
    dev10[0xc0/4]=P(chains.data())+chains.size()*4;
    U t[0x60/4]{};
    t[0x38/4]=1;
    t[0x58/4]=P(&texture);
    U context[]{0,U(p.x),U(p.y),P(t),0};
    Regs x{0,P(dev9)}, y{0,P(dev10)};
    Call(0xb9d210,x);
    Call(0xbb1e90,y);
    Call(0xb9d390,x,{P(&input)});
    Call(0xbb1f40,y,{P(&input)});
    Call(0xb9d3c0,x,{P(&a)});
    Call(0xbb1fa0,y,{P(&b)});
    Call(0xb9d2d0,x,{P(context)});
    Call(0xb9d350,x);
    Call(0xb9d360,x,{U(visible)});
    Call(0xb9d240,x);
    Call(0xbb1ea0,y);
    Call(0xb9d280,x,{flags});
    Call(0xbb1eb0,y,{flags});
}
#include "../frame_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 100);
}
