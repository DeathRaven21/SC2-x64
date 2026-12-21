#include "script_task.h"
#include "unit_runtime.h"
#include "commandtask.h"
#include "../cmdpickup_fixture.h"

namespace cmdpickup {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Rules {
    U* vt;
    U methods[51]{},empty[8]{};
    static U __thiscall Lookup(Rules* r,const char*) { return P(r->empty); }
    Rules():vt(methods) { methods[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Original {
    script32::State vm;
    Rules rules;
    U sim[0xb70/4]{},s=P(sim),map[0x1578/4]{},army[0x200/4]{0x137c9bc},bp[0x940/4]{0x135aef0};
    U db[22]{},head=P(db)+0x18,region[4]{0x100010,256,0,0},ref[2]{P(region),100},handles[6]{};
    U grids[5]{0,P(handles),P(handles+6),0,0},manager=P(grids);
    unsigned char regions[256]{};
    unit32::Unit cargo,carrier;
    U u=cargo.Obj(),v=carrier.Obj(),p=0,motion[0x1f0/4]{},waiting[10]{},children[2]{},thread[7]{},stage[5]{};
    U queues[2][12]{},entries[2][2]{},commands[2][0x160/4]{},task=0;
    command32::Task parent{};

    Original() {
        Check(!vm.Run(script));
        U blank[0x7c/4]{};
        Check(Call(0x6ca060,{0,0,0,0,P(blank)})==P(blank));
        for (U i=0x30/4;i<0x7c/4;++i) Show(blank[i]);
        Call(0x6d3e00,{},{P(blank)});
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(map);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0x92c)=P(&manager);Word(s+0x9cc)=P(db);
        region[3]=P(regions);for (U& h:handles) h=P(ref);
        map[4]=map[5]=16;Word(head)=Word(head+4)=head;
        Word(P(bp)+0x7f8)=3;
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Begin(const Trial& t) {
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        std::memset(regions,1,sizeof regions);if (t.unreachable) regions[2+3*16]=255;
        cargo=unit32::Unit{};carrier=unit32::Unit{};
        for (U a:{u,v}) {
            Call(0x4fb060,{},{a+8});unit32::SetupEntity(a+8,true);scripttask32::Attach(vm,a+8,a==u?"cargo":"carrier");
            Word(a+0x19c)=P(bp);Word(a+0x1ac)=s;Word(a+0x1b0)=P(army);Word(a+0x198)=1+(a==v);
            Word(a+0x48)=P(waiting);Word(a+0x154)=1;Word(a+0xa0)=Bits(1);
            Word(a+0xb0)=Bits(a==u?2.f:2.f+t.distance);Word(a+0xb8)=Bits(3);
            Word(a+0xb4)=Bits(a==u?0.f:19.f);
            auto* q=queues[a==v];auto* ent=entries[a==v];
            Word(a+0x75c)=P(q);q[4]=P(ent);q[5]=P(ent)+8;
            ent[0]=P(commands[t.different && a==v])+4;
        }
        Word(v+0xa0)=Bits(.8f);Word(v+0xa8)=Bits(.6f);
        Word(v+0x1e8)=Word(v+0x1ec)=P(children);Word(v+0x1f0)=P(children+2);
        Word(u+0x318)=t.CargoState();Word(v+0x318)=t.CarrierState();Word(v+0x31c)=U(t.holding)<<11;
        Word(u+0x35c)=t.path;Word(P(bp)+0x7f0)=Bits(t.range);
        std::memset(motion,0,sizeof motion);motion[0]=u;motion[0x7c/4]=motion[0x80/4]=1;
        if (t.kind!=4) Word(u+0x758)=P(motion);
        Byte(v+0x18d)=t.kind==1;Byte(u+0x18d)=t.kind==3;
        p=Call(0x6a7240,{},{v});if (t.kind!=2) Word(v+0x864)=p;
        U temp[2]{};
        if (t.pending) Call(0x630920,{p+0xe8},{P(temp),u});
        Call(0x630920,{p+0x88},{P(temp),u});Word(p+0x30)=3;
        if (t.active) Call(0x6a5b80,{0,p});
        Call(0x408d00,{P(stage)});Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),u,s,0});
    }
    bool Create(U kind) {
        task=Call(0x6ca5e0,{0,0,0,0,kind==0?0:v,P(&parent)});
        Show(task!=0);
        if (!task) return false;
        Check(Word(task)==0x136931c && thread[4]==task && Word(task+0x28)==P(&parent.result));
        Show(Word(task+0x3c));
        for (U off=0x40;off<0x78;off+=4) Show(Word(task+off));
        return true;
    }
    int Execute() { return int(Call(0x6ca660,{0,task})); }
    void Snapshot() {
        Show(Word(task+0x24));Show(Byte(task+0x38));Show(Word(task+0x78));Show(Word(u+0x318));
        Show(thread[4]!=task);Show(Word(p+0x2c));Show(Word(p+0x30));
    }
    bool Move() {
        U child=thread[4];if (child==task) return false;
        Check(Word(child)==0x1369d9c && Word(child+0x54)==task);
        Show(Word(child+0x58));Show(Word(child+0x5c));Show(Word(child+0x70));
        Call(0x6eadb0,{0,child},{1});Check(thread[4]==task);return true;
    }
    void Approach(float d) { Word(u+0xb0)=Bits(2+d);Word(v+0xb0)=Bits(2); }
    void KillCarrier() { Byte(v+0x18d)=1; }
    void LoseMotion() { Word(u+0x758)=0; }
    void Stop() { Word(v+0x318)=0; }
    void Ready() { Word(v+0x318)=0x800100;Word(v+0x31c)=0;Call(0x6a5b80,{0,p}); }
    void Drop(bool partial) {
        if (partial) Word(task+0x3c)=Bits(7);
        Call(0x6ca3a0,{0,task},{1});Check(thread[4]==P(&parent));
    }
    void End() {
        Show(parent.result);Show(Word(u+0x318));Show(Word(u+0x154));Show(Word(u+0x77c)==v+4);
        Show(motion[0x78/4]);Show(Word(p+0x2c));Show(Word(p+0x30));
        Show(Call(0x6a4b90,{0,p},{u})&1);Show(Byte(p+0x110));
        parent.Drop();Call(0x408570,{},{P(thread)});
        Byte(u+0x18d)=1;Call(0x6a6cd0,{0,p},{1});
        for (U a:{u,v}) Call(0x4fb400,{},{a+8});
        Check(!vm.Top() && Word(head)==head);Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace cmdpickup
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220}) Call(f);
    int result=cmdpickup::Run<cmdpickup::Original>(argc,argv);
    scripttask32::Finish();return result;
}
