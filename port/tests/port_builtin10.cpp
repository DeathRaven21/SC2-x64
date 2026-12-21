#include "builtin10_fixture.h"
using namespace builtin10;

static void Test() {
    RuntimeD3D10 runtime({Load,Lookup,Unload});
    Require(runtime.Load());
    BuiltinEffects10 fx;
    Require(fx.Initialize(&d,runtime.effects)==!flags);
    auto& b=fx.Blit();
    Require(fx.Layouts()==effects && b.effect==effects+1 && b.technique==&tech);
    Require(b.vertices==((flags&1) ? nullptr : &buffer));
    Require(b.layout==((flags&2) ? nullptr : &layout));
    fx.Reset();
    Require(!fx.Layouts() && !b.effect && !b.technique && !b.vertices && !b.layout);
}
int main(int argc,char** argv) {
    return Run(argc>1 ? std::atoi(argv[1]) : 4,Test);
}
