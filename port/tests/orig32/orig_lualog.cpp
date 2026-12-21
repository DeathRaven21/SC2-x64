#include "script_state.h"
#include "console_output.h"
#include "log_fixture.h"
#include "../lualog_fixture.h"

static bool ScriptLine(int,int category,const std::string& text,const std::vector<std::string>& context,int) {
    lualog::Check(category==1 && context.empty());
    lualog::Emit('L',text.c_str());
    return false;
}
namespace lualog {
using namespace script32;
struct Original {
    State vm;
    U L=vm.Get();
    console32::Handler output{0,[](U,const char* line) { Emit('C',line); }};
    Original() {
        output.Add();
        L_attach(0);
        for (U init:{0x1066580,0x1066590,0x10665a0,0x10665b0}) {
            auto head=At<U>(init==0x1066580 ? 0x1528298 : 0x1528288);
            auto prior=*head;
            auto* b=At<U>(Call(init));
            Check(*head==P(b) && b[4]==prior && !b[6]);
            Metadata(At<char>(b[1]),At<char>(b[2]),At<char>(b[3]));
            Call(*At<U>(*b),{0,P(b)},{P(vm.wrapper)});
        }
    }
    ~Original() { L_detach(0); }
    void Direct() {
        for (auto* s:{"direct","arg"}) Call(0xecf870,{},{L,P(s)});
        for (U fn:{0x501bd0,0x501c80,0x501d30,0x501de0})
            Check(!Call(fn,{0,0,0,0,0,P(vm.wrapper)}) && vm.Top()==2);
        Call(0x426690,{},{L,2});
    }
    void Run(const std::string& code) {
        if (!vm.Run(code.c_str()) && !vm.Top()) return;
        auto* error=At<char>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"lualog: %s\n",error?error:"stack");
        std::abort();
    }
};
} // namespace lualog

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    InitLog();
    L_open(0,"lualog");
    L_write(1,"ready");
    L_close(0);
    console32::PrepareOutput();
    Call(0x417a30);
    return lualog::Run<lualog::Original>(argc>1 ? std::atoi(argv[1]) : 128);
}
