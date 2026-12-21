#include "script_state.h"
#include <cstdio>

namespace access_test {
using namespace script32;
static const char* __thiscall Name(void*) { return "ScriptFixture"; }
static void Metadata(unsigned n) {
    U methods[]={0,0,0,P(reinterpret_cast<void*>(Name))};
    U type[25]{P(methods)},fields[5*19]{},ref[2]{};
    std::printf("%s ",reinterpret_cast<const char*>(Call(0x50e0a0,{P(ref)})));
    type[0x3c/4]=P(fields);
    type[0x40/4]=P(fields+5*n);
    ref[1]=P(type);
    std::printf("%s %u ",reinterpret_cast<const char*>(Call(0x50e0a0,{P(ref)})),Call(0x50e0d0,{P(ref)}));
}
static void Evaluate(const char* input,int index) {
    State state;
    U L=state.Get();
    char source[128];
    std::snprintf(source,sizeof(source),"sample=%s env={v='local'} v='outer'",input);
    if (state.Run(source)) std::abort();
    Call(0x46f8c0,{},{L,P("sample")});
    U top=*reinterpret_cast<U*>(L+0x20)-8;
    std::printf("%u",Call(0x50e2f0,{},{top}));
    for (int i=-3;i<=3;++i) std::printf("%u",Call(0x50e310,{},{L,U(i)}));
    Call(0x426690,{},{L,1});
    if (Load(L,"return v","@fixture")) std::abort();
    Call(0x46f8c0,{},{L,P("env")});
    Call(0x50e210,{},{L,U(index)});
    if (state.Top()!=1 || Call(0xececf0,{},{L,0,1,0})) std::abort();
    std::printf(" %s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
    Call(0x426690,{},{L,1});
}
} // namespace access_test
#include "../scriptaccess_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return access_test::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
