#include "console.h"
#include "script_state.h"
#include "../uiconsole_fixture.h"

namespace uiconsole {
static U& W(U addr) { return *reinterpret_cast<U*>(addr); }
// The runner lacks the MSVC runtime for unwinding thrown Lua exceptions.
// Verify each catch type, execute its thunk and check the false result path.
static void Catch(U fn,U thunk) {
    U info=W(W(fn+6)+1);
    Check(W(info)==0x19930522 && W(info+12)==1);
    U block=W(info+16),entry=W(block+16);
    Check(W(block+12)==1 && W(entry+12)==thunk);
    Check(!std::strcmp(reinterpret_cast<const char*>(W(entry+4)+8),".?AVruntime_error@std@@"));
    Check(Call(thunk)==thunk+6 && (W(thunk+11)&0xffff)==0xc032);
}
struct Original {
    U view[0x550/4]{},controller[16]{};
    script32::State vm;
    console32::Handler handler{0,[](U,const char* line){Message(line);}};
    Original() {
        Check(!vm.Run(setup));
        W(0x18ca654)=controller[12]=view[0x28/4]=P(vm.wrapper);
        W(0x18ca5d0)=P(controller);
        for (U i:index) Call(0x108a3d0+i*64);
        for (auto* name:names) {
            auto* c=console32::FindCommand(name);
            Check(c);
            std::printf("%s %s\n",c->name,c->help);
        }
        Catch(0xa3b710,0xa3b85b);
        Catch(0xa3b880,0xa3b9ca);
        handler.Add();
    }
    ~Original() {
        handler.Remove();
        for (int i=7;i>=0;--i) Call(0x10bbfe0+index[i]*48);
        for (auto* name:names) Check(!console32::FindCommand(name));
        W(0x18ca63c)=W(0x18ca5d0)=W(0x18ca654)=0;
    }
    void Begin(bool session,const char* mode) {
        Check(!vm.Run(mode));
        W(0x18ca63c)=session?P(view):0;
    }
    void Visit(const char* cmd) {
        Check(!vm.Run("trace=''"));
        if (cmd) console32::ExecuteCommand(cmd);
        else {
            std::printf(" %u",Call(0xa3b710)&255);
            std::printf(" %u",Call(0xa3b880)&255);
        }
        Check(vm.Top()==0);
        Call(0x46f8c0,{},{vm.Get(),P("trace")});
        std::printf(" <%s>",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace uiconsole
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=uiconsole::Run<uiconsole::Original>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
