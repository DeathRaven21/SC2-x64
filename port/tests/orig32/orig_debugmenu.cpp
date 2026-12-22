#include "console.h"
#include "script_state.h"
#include "../debugmenu_fixture.h"

namespace debugmenu {
static U& W(U addr) { return *reinterpret_cast<U*>(addr); }
struct Original {
    U view[0x550/4]{},controller[16]{};
    script32::State vm;
    console32::Handler handler{0,[](U,const char* line){Message(line);}};
    Original() {
        Check(!vm.Run(setup));
        W(0x18ca654)=controller[12]=view[0x28/4]=P(vm.wrapper);
        W(0x18ca5d0)=P(controller);
        for (U f:{0x1088310,0x1088320,0x10883c0}) Call(f);
        for (auto* name:names) {
            auto* c=console32::FindCommand(name);
            Check(c);
            std::printf("%s %s\n",c->name,c->help);
        }
        handler.Add();
    }
    ~Original() {
        handler.Remove();
        for (U f:{0x10ba750,0x10ba6c0,0x10ba6a0}) Call(f);
        for (auto* name:names) Check(!console32::FindCommand(name));
        W(0x18ca63c)=W(0x18ca5d0)=W(0x18ca654)=0;
    }
    void Visit(bool session,float x,float y,const char* cmd) {
        Check(!vm.Run("trace=''"));
        W(0x18ca63c)=session?P(view):0;
        std::memcpy(view+0x528/4,&x,4);
        std::memcpy(view+0x52c/4,&y,4);
        console32::ExecuteCommand(cmd);
        Check(vm.Top()==0);
        Call(0x46f8c0,{},{vm.Get(),P("trace")});
        std::printf(" <%s>",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace debugmenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=debugmenu::Run<debugmenu::Original>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
