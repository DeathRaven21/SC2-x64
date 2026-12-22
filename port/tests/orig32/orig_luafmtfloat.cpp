#include "script_state.h"
#include "../luafmtfloat_fixture.h"

namespace luafmt {
struct Original {
    script32::State vm;
    U L=vm.Get();
    Original() { if (vm.Run(Program().c_str())) std::abort(); }
    std::string Format(float x) {
        Call(0xecf870,{},{L,P("x")});
        Call(0x50df20,{},{L,Bits(x)});
        Call(0x4709a0,{},{L,U(-10002)});
        if (vm.Run("r=build(x)")) std::abort();
        Call(0x46f8c0,{},{L,P("r")});
        std::string text(reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        return text;
    }
};
} // namespace luafmt

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return luafmt::Run<luafmt::Original>(argc,argv);
}
