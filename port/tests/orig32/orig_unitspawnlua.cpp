#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "sim_spawn.h"
#include "../unitspawnlua_fixture.h"

namespace unitspawnlua {
using namespace aibrain32;
struct Original {
    static inline Original* self;
    script32::State vm;
    Sim sim;
    U army[0x310/4]{0x137c9bc},slot=P(army);
    U bp[8]{},args[5]{};
    unit32::Unit created;
    int calls=0;
    static U __stdcall Construct(U memory,spawn32::Creation* request) {
        auto& c=*request;
        auto& d=*self;
        ++d.calls;
        Check(c.army==P(d.army) && c.bp==P(d.bp) && !c.builder);
        if (c.data[0]) Check(c.data[1]==d.args[1] && c.data[2]==d.args[2]);
        Show(d.sim.rules.lookup,c.pose,c.flag24,c.flag25,c.mode,c.flag30,!!c.data[0]);
        Call(0xefe003,{},{memory});
        return d.created.Obj();
    }
    Original() {
        self=this;
        sim.rules.reply=P(bp);
        army[0x30c/4]=1;
        army[0x268/4]=P(&sim);
        auto& name=*reinterpret_cast<stats32::Text*>(army+3);
        std::strcpy(name.small,"ARMY_1");name.size=6;name.capacity=15;
        sim.data[0x938/4]=P(&slot);
        sim.data[0x93c/4]=P(&slot)+4;
        Call(0xecd720,{},{vm.Get(),P(&sim)});
        Apply(vm);
        blueprint32::Run(vm,init);
        Get(P(vm.wrapper),created.words+10,"created");
        Get(P(vm.wrapper),args,"data");
        HookJump(0x7958b0,reinterpret_cast<void*>(Construct));
    }
    ~Original() {
        Call(0xecd720,{},{vm.Get(),0});
        Release(args);
        Release(created.words+10);
        self=nullptr;
    }
    void RunCase(const std::string& script) {
        calls=0;
        blueprint32::Run(vm,script);
        Check(calls==2);
    }
};
} // namespace unitspawnlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    auto stop=aibrain32::Word(0x152933c);
    Call(0x107bbe0);
    Call(0x107bbf0);
    using aibrain32::Word;
    for (auto f=Word(0x152933c);f!=stop;f=Word(f+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(f+4)),
                    reinterpret_cast<char*>(Word(f+8)),reinterpret_cast<char*>(Word(f+12)));
    return unitspawnlua::Cases<unitspawnlua::Original>(argc,argv);
}
