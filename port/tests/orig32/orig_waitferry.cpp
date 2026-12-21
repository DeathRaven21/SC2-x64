#include "script_task.h"
#include "commandtask.h"
#include "unit_runtime.h"
#include "../waitferry_fixture.h"

namespace waitferry {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits=0;
    static U __thiscall Lookup(Rules* r,const char* name) {
        Check(!std::strcmp(name,"TRANSPORTATION"));Show(0xaa);
        return P(r->category);
    }
    Rules() : vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[2]=1;category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Original {
    script32::State vm;
    Rules rules;
    U sim[0xb70/4]{},s=P(sim),bp[0x940/4]{0x135aef0},stage[5]{},thread[7]{};
    unit32::Unit unit,beacon,carrier;
    command32::Task parent{};
    U u=unit.Obj(),b=beacon.Obj(),c=carrier.Obj(),task=0;
    Original() {
        Check(!vm.Run(script));
        Word(s+0x8cc)=P(&rules);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        scripttask32::Attach(vm,u+8,"passenger");
        for (U x:{u,b,c}) {
            Word(x+0x19c)=P(bp);Word(x+0x1ac)=s;Word(x+0xa0)=Bits(1);
        }
        bp[0x5c/4]=37;
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),u,s,0});
    }
    ~Original() {
        parent.Drop();Call(0x408570,{},{P(thread)});
        Call(0x4fb400,{},{u+8});
    }
    void Begin(Trial t) {
        Byte(u+0x9b2)=0;Word(u+0x318)=t.Initial();
        Byte(b+0x18d)=t.DeadBeacon();Byte(c+0x18d)=t.DeadCarrier();
        // Only presence is queried. The pickup child is marked boarded before deletion.
        Word(c+0x864)=t.Interface()?1:0;
        rules.bits=t.Category()?32:0;
        Word(b+0xb0)=Bits(t.X());Word(b+0xb4)=Bits(7);Word(b+0xb8)=Bits(t.Z());
        U goal[9]{};
        for (U i=0;i<9;++i) goal[i]=t.Cell(i);
        U target=t.NoBeacon()?0:b;
        task=Call(0x6df1a0,{},{P(&parent),P(goal),target});
        Check(task && Word(task)==0x1369afc && thread[4]==task && Word(task+0x10)==P(&parent));
        Check(Word(task+0x30)==P(&parent) && Word(task+0x28)==P(&parent.result));
        Check(Word(task+0x34)==(target?target+4:0));
        Check(!std::memcmp(goal,reinterpret_cast<void*>(task+0x3c),sizeof(goal)));
    }
    void Assign(bool attached) {
        Call(0x630860,{u+0x784,0,0,0,c});
        Word(u+0x318)=(Word(u+0x318)&~0x4000u)|(attached?0x4000:0);
    }
    void Attach(bool yes) { Call(0x630860,{u+0x77c,0,0,0,yes?c:0}); }
    void LoseBeacon() { Byte(b+0x18d)=1; }
    void Skip() { Word(task+0x24)=7; }
    void State() {
        Show(Word(u+0x318));Show(Byte(u+0x9b2));
        Show(Word(u+0x78c)==b+12);Show(Word(u+0x784)==c+4);
        Show(Word(u+0x77c)==c+4);Show(parent.result);
    }
    int Step() {
        int delay=int(Call(0x6def80,{0,task}));
        Show(delay);Show(Word(task+0x24));State();
        U child=thread[4];
        if (child!=task) {
            Check(Word(child+0x10)==task && Word(child+0x28)==P(&parent.result));
            if (Word(child)==0x1369d9c) {
                Check(Word(child+0x54)==P(&parent));
                Show(1);Show(Word(child+0x58));Show(Word(child+0x5c));Show(Word(child+0x70));
            } else {
                Check(Word(child)==0x136931c && Word(child+0x30)==c+4);
                Show(2);Show(Word(child+0x24));Show(Word(child+0x3c));Byte(child+0x38)=1;
            }
            Call(bvser32::Slot(child,0),{0,child},{1});
        } else Show(0);
        Check(thread[4]==task);
        return delay;
    }
    void Finish() {
        Call(0x6dedf0,{0,task},{1});
        State();
        Check(thread[4]==P(&parent) && !Word(b+4) && !Word(b+12));
        Check(!Word(c+4) && !Word(u+0x78c) && !Word(u+0x784));
        Call(0x46f8c0,{},{vm.Get(),P("events")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("events=''"));
    }
};
} // namespace waitferry
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220}) Call(f);
    int rc=waitferry::Cases<waitferry::Original>(argc,argv);
    scripttask32::Finish();return rc;
}
