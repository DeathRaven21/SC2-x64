#include "script_state.h"
#include "../luaslots_fixture.h"

namespace luaslots {
using namespace script32;
struct Driver {
    State vm;
    U state=vm.Get();
    void Push(const std::string& code) {
        if (vm.Run(code.c_str())) std::abort();
        Call(0x46f8c0,{},{state,P("sample")});
    }
    int Type(int index) {
        U bad=0;
        auto* slot=reinterpret_cast<U*>(Call(0x41af80,{},{state,U(index),P(&bad)}));
        return bad ? -1 : int(*slot);
    }
    void Trace(int index) {
        U arg[]{P(vm.wrapper),U(index)};
        auto original=Type(index);
        auto len=Call(0x5d6450,{},{state,U(index)});
        if (Call(0x5d64d0,{P(arg)})!=len || Call(0x5d6490,{P(arg)})!=len || Type(index)!=original)
            std::abort();
        // A Lua closure is a separate value tag (9) in the original VM.
        // Keep the exact raw tag check above and compare the common Lua type.
        std::printf("%d.%u ",original==9 ? 6 : original,len);
    }
    void Fetch(int key,int table) {
        U arg[]{P(vm.wrapper),U(table)},out[2]{};
        if (Call(0x5d6400,{0,U(key),0,0,0,P(out)},{P(arg)})!=P(out) ||
            out[0]!=P(vm.wrapper) || out[1]!=2 || vm.Top()!=2) std::abort();
        Trace(2);
        Call(0x426690,{},{state,1});
    }
    void Userdata(unsigned size) {
        Call(0xed0070,{},{state,size});
        U first[5]{},second[5]{};
        Call(0x46f450,{0,P(first)},{P(vm.wrapper),U(-1)});
        Call(0x4268a0,{0,P(second)},{P(first)});
        Call(0x5b7c10,{P(first)});
        Call(0x5b7c10,{P(first)});
        Trace(-1);
        Call(0x5b7c10,{P(second)});
        if (first[0] || second[0]) std::abort();
        Call(0x426690,{},{state,1});
    }
    void Clear() { Call(0x426690,{},{state,1}); }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    std::printf("%u\n",Call(0x5d6520));
    return luaslots::Run<luaslots::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
