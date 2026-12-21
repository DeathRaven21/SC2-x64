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
    U bp[0x950/4]{},args[5]{};
    U pose[40]{},actor[8]{P(pose)},children[2]{},thread[16]{};
    unit32::Unit created,parent;
    int calls=0;
    bool fail=false;
    static U __stdcall Construct(U memory,spawn32::Creation* request) {
        auto& c=*request;
        auto& d=*self;
        ++d.calls;
        Check(c.army==P(d.army) && c.bp==P(d.bp) && !c.builder);
        if (c.data[0]) Check(c.data[1]==d.args[1] && c.data[2]==d.args[2]);
        Show(d.sim.rules.lookup,c.pose,c.flag24,c.flag25,c.mode,c.flag30,!!c.data[0]);
        Call(0xefe003,{},{memory});
        return d.sim.rules.reply && !d.fail ? d.created.Obj():0;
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
        Call(0x4fb060,{},{parent.Entity()});
        unit32::SetupEntity(parent.Entity(),true);
        scripttask32::Attach(vm,parent.Entity(),"parent");
        Word(parent.Obj()+0x19c)=P(bp);
        Word(parent.Obj()+0xa0)=Word(parent.Obj()+0x1b4)=0x3f800000;
        Word(parent.Obj()+0x1e8)=Word(parent.Obj()+0x1ec)=P(children);
        Word(parent.Obj()+0x1f0)=P(children+2);
        Word(created.Obj()+0x48)=P(thread);
        HookJump(0x7958b0,reinterpret_cast<void*>(Construct));
    }
    ~Original() {
        Call(0xecd720,{},{vm.Get(),0});
        Call(0x4fb400,{},{parent.Entity()});
        Release(args);
        Release(created.words+10);
        self=nullptr;
    }
    void Missing() {
        sim.rules.reply=0;
        blueprint32::Run(vm,"missing()");
        Check(!calls);
        sim.rules.reply=P(bp);
        fail=true;
        blueprint32::Run(vm,"missing()");
        Check(calls==2);
        fail=false;
    }
    void RunCase(const std::string& script,int n) {
        calls=0;
        float size=float(n%10)*.75f;
        std::memcpy(bp+0xb4/4,&size,4);
        float current[]{.5f,.5f,-.5f,.5f,3.f,float(n),-4.f};
        float pending[]{1.f,0,0,0,5.f,8.f,float(n)};
        std::memcpy(&Word(parent.Obj()+0xa0),current,sizeof current);
        std::memcpy(&Word(parent.Obj()+0x1b4),pending,sizeof pending);
        Word(parent.Obj()+0x82c)=n%7==4 ? 0:P(actor);
        Word(created.Obj()+0x82c)=n%7==5 ? 0:P(actor);
        blueprint32::Run(vm,script);
        Check(calls==5);
        if (n%7!=4 && n%7!=5) {
            Check(Word(created.Obj()+0x1f4)==parent.Entity()+4);
            std::printf(" %d %d",int(Word(created.Obj()+0x1fc)),int(Word(created.Obj()+0x200)));
            Check(Call(0x79eaf0,{0,created.Entity()},{parent.Entity(),0,0})&1);
        }
    }
};
} // namespace unitspawnlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    Call(0xb661b0);
    auto stop=aibrain32::Word(0x152933c);
    Call(0x107bbe0);
    Call(0x107bbf0);
    Call(0x107bc00);
    Call(0x107bc10);
    Call(0x107bc20);
    using aibrain32::Word;
    for (auto f=Word(0x152933c);f!=stop;f=Word(f+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(f+4)),
                    reinterpret_cast<char*>(Word(f+8)),reinterpret_cast<char*>(Word(f+12)));
    return unitspawnlua::Cases<unitspawnlua::Original>(argc,argv);
}
