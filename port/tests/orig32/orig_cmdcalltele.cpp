#include "cmdteleport_original.h"
#include "entity_category.h"
#include "../cmdcalltele_fixture.h"
#include <vector>

namespace cmdcalltele {
using cmdteleport::Byte;
using bvser32::Word;
struct Rules {
    U vt=P(methods),methods[51]{};
    category32::Category category{},empty{};
    bool valid=false;
    static category32::Category* __thiscall Lookup(Rules* r,const char* name) {
        return r->valid && !std::strcmp(name,"TELEPORTATION") ? &r->category:&r->empty;
    }
    Rules() {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category.Init();category.Add(0);empty.Init();
    }
    ~Rules() { category.Reset();empty.Reset(); }
};
struct Carrier {
    U* vt;
    U passenger=0;
    Events events;
    static bool __thiscall Pending(Carrier* c,U u) { Check(u==c->passenger);Show(0x40);return false; }
    static void __thiscall Remove(Carrier* c,U u,bool all) { Check(u==c->passenger && all);Show(0x18); }
    static void __thiscall RemoveWaiting(Carrier* c,U u) { Check(u==c->passenger);Show(0xa0); }
    static bool __thiscall Idle(Carrier* c) { Show(0xc4);return c->events.idle; }
    static U __thiscall Position(Carrier* c,float* p) {
        c->events.Point(p[0],p[1],p[2]);return P(p);
    }
    Carrier() {
        static U methods[50]{};
        methods[6]=P(reinterpret_cast<void*>(Remove));methods[16]=P(reinterpret_cast<void*>(Pending));
        methods[40]=P(reinterpret_cast<void*>(RemoveWaiting));methods[47]=P(reinterpret_cast<void*>(Position));
        methods[49]=P(reinterpret_cast<void*>(Idle));vt=methods;
    }
};
struct Original : cmdteleport::Original {
    Rules rules;
    Carrier carrier;
    Events& events=carrier.events;
    std::vector<U> db=std::vector<U>(0x50174/4);
    U grid=P(db.data())+0x50160;
    U otherQueue[12]{},otherEntry[2]{},otherCmd[0x160/4]{};
    unsigned short heights[17*17]{};
    U hm[4]{P(heights),17,17};
    Original() {
        Call(0xb5a790,{grid,16},{16});Word(s+0x928)=P(db.data());
        Word(s+0x8cc)=P(&rules);map[0]=P(hm);
        carrier.passenger=u;otherQueue[4]=P(otherEntry);otherQueue[5]=P(otherEntry)+8;
    }
    ~Original() { Call(0xb5a800,{0,grid}); }
    void Begin(const Scene& d) {
        Prepare(d);
        rules.valid=d.valid;events.Setup(d);
        std::memset(reinterpret_cast<void*>(Word(grid)),0,16*4);
        Byte(P(bp)+0x2d6)=1;Word(P(bp)+0x7f0)=Bits(d.radius);
        Byte(P(bp)+0xdc)=Byte(P(bp)+0xdd)=2;
        Word(u+0x768)=0;
        Word(v+0x864)=P(&carrier);Word(v+0x75c)=P(otherQueue);
        otherEntry[0]=(d.otherCommand?P(otherCmd):P(cmd))+4;
        Word(v+0xb0)=Bits(2+d.distance);Word(v+0xb4)=Bits(3);Word(v+0xb8)=Bits(3);
        Word(v+0x758)=d.mobile?P(motion):0;Word(v+0x318)=d.loading?0x100:0;
        if (d.kind==1) Kill();
        if (d.kind==6) KillPassenger();
    }
    bool Create(const Scene& d) {
        task=Call(0x6cbb10,{0,0,0,0,d.kind==0?0:v},{P(&parent)});
        Show(task!=0);
        if (!task) return false;
        Check(Word(task)==0x13693b4 && Word(task+0x30)==v+4 && Word(task+0x28)==P(&parent.result));
        Show(Word(task+0x40));Snapshot();
        return true;
    }
    void KillPassenger() { Byte(u+0x18d)=1; }
    void UnitState() {
        Show(Word(u+0x318));Show(Word(u+0x330));
        for (U i=0;i<4;++i) Show(Word(u+0x8b4+i*4));
        Show(Word(Word(grid)+40));Show(Word(Word(grid)+44));
    }
    void Snapshot() {
        Show(State());Show(Word(task+0x3c));Show(Byte(task+0x38));Show(Byte(task+0x39));
        UnitState();
    }
    int Step() { int d=int(Call(0x6cbbf0,{0,task}));Show(d);Snapshot();return d; }
    bool Child() {
        U p=thread[4];
        if (p==task) return false;
        if (Word(p)==0x1369d9c) { Show(1);return Moved(); }
        Check(Word(p)==0x136a3a4 && Word(p+0x50)==v+4 && Word(p+0x58)==P(cmd));
        Show(2);Show(Word(p+0x24));Show(Word(p+0x78));Show(Byte(p+0x70));Show(Byte(p+0x71));
        for (U off:{0x3c,0x40,0x44}) Show(Word(p+off));
        Show(Call(0x6f9760,{0,p}));Show(Call(0x6f9760,{0,p}));
        Call(0x6f9600,{0,p},{1});Show(Word(task+0x2c));
        return false;
    }
    void Drop() { Call(0x6cb8d0,{0,task},{1}); }
    void End(const Scene& d) {
        Show(parent.result);UnitState();
        Angle(CallF(0x6ced50,{},{Bits((int(d.id)-512)*.03125f)}));
        Finish();
    }
};
} // namespace cmdcalltele
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    cmdteleport::TestCatch(0x6cdb04,0x6cdacc);
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220,0x1074bb0,0x1072be0,0x1097ec0}) Call(f);
    bvser32::Word(0x18f95e8)=1;
    int result=cmdcalltele::Run<cmdcalltele::Original>(argc,argv);
    scripttask32::Finish();return result;
}
