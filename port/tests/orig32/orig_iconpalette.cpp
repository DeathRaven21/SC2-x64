#include "script_state.h"
#include "bvser.h"
#include "../iconpalette_fixture.h"

namespace iconpalette {
using bvser32::Word;
static U environment[5],cleanup;
static int __cdecl Register(U fn) { cleanup=fn;return 0; }
static U __cdecl Environment() { return P(environment); }
static U __cdecl Solid(U out,U argb) {
    Word(out)=argb;Word(out+4)=0;
    return out;
}
} // namespace iconpalette
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace iconpalette;
    script32::Runtime runtime;
    bvser32::Redirect();
    HookJump(0x539a60,reinterpret_cast<void*>(Environment));
    HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
    Call(0x1065f10);
    script32::State vm;
    if (vm.Run("function import() return _G end")) std::abort();
    Call(0x50a1a0,{},{P(environment),P(vm.wrapper),P("colors")});
    int result=Run(argc,argv,[&](const std::string& script) {
        if (vm.Run(script.c_str(),"@palette")) std::abort();
        U state[0xac/4]{};
        if (Call(0xa5e7a0,{},{P(state)})!=P(state)) std::abort();
        Print(state[0x20/4]);
        for (unsigned i=0x48/4;i<0x98/4;i+=4) {
            if (state[i+1]!=state[i+2]) std::abort();
            Print((state[i+3]-state[i+1])/52);
        }
        for (unsigned i=0x98/4;i<0xac/4;++i) Print(state[i]);
        Call(0xa63760,{},{P(state)});
        if (vm.Top()) std::abort();
    });
    HookJump(0xefdfec,reinterpret_cast<void*>(Register));
    Call(0x108c4c0);
    if (cleanup!=0x10bd630 || Word(0x18efefc)) std::abort();
    Call(cleanup);
    U temp=0;
    Call(0xa62580,{P(&temp)});
    auto make=[] {
        auto p=P(std::malloc(0xac));
        if (!p || Call(0xa5e7a0,{},{p})!=p) std::abort();
        return p;
    };
    temp=make();
    Call(0xa62580,{P(&temp)});
    Call(0xa625a0,{make()});
    temp=make();
    U old=Word(0x18efefc),next=temp;
    Call(0xa62a60,{P(&temp)});
    if (temp!=old) std::abort();
    for (U read:{0xa625d0,0xa625e0,0xa625f0})
        if (Call(read)!=next) std::abort();
    Call(0xa62580,{P(&temp)});
    Call(0xa625a0,{make()});
    Call(cleanup);
    Word(0x18efefc)=0;
    Call(0x422870,{0,P(environment)});
    Call(0x109b920);
    return result;
}
