#include "script_state.h"
#include "../gamelibs_fixture.h"

using script32::U;
struct Original {
    script32::State vm;
    U L=vm.Get();
    Original() {
        for (U f:{0xee5b10,0xee6620}) {
            Call(f,{},{L});
            Call(0x41aed0,{},{L,0});
        }
    }
    void Eval(const char* code) {
        int rc=vm.Run(code,"@gamelibs");
        if (rc || vm.Top()) {
            std::fprintf(stderr,"status %d top %d %.30s\n",rc,vm.Top(),code);
            std::fprintf(stderr,"Lua failure: %s\n",
                         reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
            std::abort();
        }
    }
    std::string Result() {
        Call(0x46f8c0,{},{L,P("result")});
        std::string result=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        Call(0x426690,{},{L,1});
        return result;
    }
};
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return gamelibs::Run<Original>(argc,argv);
}
