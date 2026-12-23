#include "script_state.h"
#include "entity_catch.h"
#include "statvalues.h"
#include "../gamecommand_fixture.h"

namespace gamecommand {
static U wrapper;
static U __cdecl Current() { return wrapper; }
static void __cdecl Message(const char* title,const char* text) { Dialog(title,text); }
struct Original {
    script32::State vm;
    U L=vm.Get();
    Original() {
        wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(Current));
        HookJump(0x523860,reinterpret_cast<void*>(Message));
        Check(!vm.Run(Script()));
        Call(0xecf870,{},{L,P("marker")});
    }
    std::string Path(const char* map) {
        stats32::Text path{};
        Check(Call(0xc9a320,{},{P(&path),P(map)})==P(&path));
        return stats32::Take(path);
    }
    void Fail() {
        // Execute the original handler with its expected exception and
        // argument slots. No exception crosses the two compiler runtimes.
        U error[10]{0x131f1cc},storage[32]{};
        auto* frame=storage+24;
        frame[-6]=P(error);
        frame[2]=P("error-map");
        std::strcpy(reinterpret_cast<char*>(error+4),"failure");
        error[8]=7;
        error[9]=15;
        Check(entitycatch32::InvokeCatch(0xc9a49c,P(frame))==0xc9a501);
    }
    std::string Result(const char* key) {
        Check(vm.Top()==1 && !std::strcmp(reinterpret_cast<char*>(Call(0x41b060,{},{L,1})),"marker"));
        Call(0x46f8c0,{},{L,P(key)});
        auto* text=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        Check(text);
        std::string value=text;
        Call(0x426690,{},{L,1});
        return value;
    }
    std::string Scenario(const char* path,bool perf) {
        Check(Call(0xc9a3e0,{},{P(path),U(perf)})&255);
        return Result("trace");
    }
    std::string Direct(const char* path,bool perf) {
        U fn[5]{},result[5]{};
        Check(Call(0x50a1a0,{},{P(fn),wrapper,P("/fixture")})==P(fn));
        Check(Call(0xca4660,{0,P(fn)},{P(result),P(path),U(perf)})==P(result));
        Call(0x422870,{0,P(fn)});
        Check(vm.Top()==1);
        Call(0x46f8c0,{},{L,P("record")});
        Call(0x4267e0,{0,P(result)});
        Call(0x422870,{0,P(result)});
        Check(!Call(0xececf0,{},{L,1,0,0}));
        return Result("result");
    }
};
} // namespace gamecommand

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return gamecommand::Run<gamecommand::Original>(argc,argv);
}
