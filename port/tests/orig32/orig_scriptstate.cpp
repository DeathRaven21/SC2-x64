#include "script_state.h"
#include <cstdio>
using namespace script32;

static void __cdecl Once(int*,void*) {}
static void __stdcall Log(void*,int category,const char* text) { std::printf("%d %s\n",category,text); }

static void Test(const char* script) {
    State state;
    if (state.Run(script) || state.Top()) std::abort();
    U L=state.Get();
    Call(0x46f8c0,{},{L,P("test")});
    Call(0x46f880,{},{L,U(-1),P("item")});
    Call(0x46f880,{},{L,U(-1),P("word")});
    std::printf("%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
    Call(0x426690,{},{L,2});
    U nil[5]{},table[5]{},it[16]{};
    Call(0x46f3c0,{0,P(nil)},{P(state.wrapper)});
    Call(0x4267e0,{0,P(nil)});
    if (!Call(0x46f400,{},{L,U(-2)})) std::abort();
    Call(0x46f490,{},{L,U(-1)});
    Call(0x46f490,{},{L,U(-1)});
    Call(0x46f450,{0,P(table)},{P(state.wrapper),U(-1)});
    Call(0x426690,{},{L,1});
    Call(0x46f6b0,{0,P(it)},{P(table)});
    for (int n=0;n<2;++n) {
        if (!(Call(0x46f2c0,{0,P(it)})&255) || Call(0x46f260,{0,P(it+5)})) std::abort();
        U word[5]{},absent[5]{};
        Call(0x46f3a0,{0,P(it+10)},{P(word),P("word")});
        Call(0x46f3a0,{0,P(it+10)},{P(absent),P("absent")});
        if (Call(0x46f260,{0,P(word)}) || !Call(0x46f260,{0,P(absent)})) std::abort();
        const auto* text=reinterpret_cast<const char*>(Call(0xecd2d0,{0,P(word)}));
        std::printf("%s\n",text);
        Call(0x41f710,{0,P(absent)});
        Call(0x41f710,{0,P(word)});
        Call(0x46f2d0,{0,P(it)});
        if ((Call(0x46f2c0,{0,P(it)})&255) || state.Top()) std::abort();
        if (!n) Call(0x46f690,{0,P(it)});
    }
    Call(0x46f2e0,{0,P(it)});
    Call(0x41f710,{0,P(table)});
    Call(0x41f710,{0,P(nil)});
}

#include "../scriptstate_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Runtime runtime;
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0xb7cc40,reinterpret_cast<void*>(Log));
    *reinterpret_cast<U*>(0x18ca788)=1;
    return RunCases(argc>1 ? std::atoi(argv[1]) : 256);
}
