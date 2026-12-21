#include "script_task.h"
#include "unit_runtime.h"
#include "commandtask.h"
#include "../cmdload_fixture.h"

namespace cmdload {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static void __cdecl Log(const char* message,...) {
    Check(!std::strcmp(message,"No teleport destination set for this teleporter. Cancelling teleportation task."));
}
struct Rules {
    U* vt;
    U methods[51]{},empty[8]{};
    static U __thiscall Lookup(Rules* r,const char*) { return P(r->empty); }
    Rules():vt(methods) { methods[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Nav {
    U* vt;
    U id;
    static void __thiscall Abort(Nav* n,bool hard) { Check(hard);Show(0x200+n->id); }
    static void __thiscall Reset(Nav* n) { Show(0x300+n->id); }
    Nav() {
        static U methods[10]{};
        methods[8]=P(reinterpret_cast<void*>(Abort));methods[9]=P(reinterpret_cast<void*>(Reset));
        vt=methods;
    }
};
struct Original {
    script32::State vm;
    Rules rules;
    U sim[0xb70/4]{},s=P(sim),map[0x1578/4]{},bp[0x940/4]{0x135aef0};
    U armyVT[48]{},army[2]{P(armyVT)},brain[64]{},db[22]{},head=P(db)+0x18;
    U space[0x50180/4]{},grid=P(space)+0x50160;
    std::uint16_t samples[(side+1)*(side+1)]{};
    U heights[3]{P(samples),side+1,side+1};
    unit32::Unit carrier,beacon,units[count];
    Nav nav[count];
    U v=carrier.Obj(),p=0,actor[6]{},queues[2][12]{},entries[2][2]{},commands[2][0x160/4]{};
    U stage[5]{},thread[7]{},cargo[count][0x940/4]{},task=0,waitingVT[1]{},waiting=P(waitingVT);
    command32::Task parent{};
    static U __thiscall Brain(U self) { return Word(self+4); }
    static bool __thiscall Flag(U) { return false; }
    static void __thiscall Destroy(U,U free) { Check(free==1); }
    Original() {
        Check(!vm.Run(script));
        for (U a:{v+8,P(brain)}) Call(0x4fb060,{},{a});
        unit32::SetupEntity(v+8,true);
        scripttask32::Attach(vm,v+8,"carrier");scripttask32::Attach(vm,P(brain),"brain");
        armyVT[7]=P(reinterpret_cast<void*>(Brain));armyVT[47]=P(reinterpret_cast<void*>(Flag));
        army[1]=P(brain);waitingVT[0]=P(reinterpret_cast<void*>(Destroy));
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(map);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0x9cc)=P(db);Word(head)=Word(head+4)=head;
        Word(s+0x928)=P(space);space[0]=s;Call(0xb5a790,{grid,side},{side});
        map[0]=P(heights);map[4]=map[5]=side;
        Byte(P(bp)+0x2d6)=1;Word(P(bp)+0xdc)=0x10302;
        Word(v+0x19c)=P(bp);Word(v+0x198)=1;Word(v+0x1b0)=P(army);Word(v+0x1ac)=s;
        Call(0x712180,{},{P(actor)});Word(v+0x82c)=P(actor);
        Word(v+0x154)=1;Word(v+0xb0)=Word(v+0xb8)=Bits(15);Word(v+0xb4)=Bits(2);
        Word(beacon.Obj()+0xb0)=Bits(13);Word(beacon.Obj()+0xb8)=Bits(12);
        Word(v+0x75c)=P(queues[0]);
        for (U i=0;i<2;++i) {
            queues[i][4]=P(entries[i]);queues[i][5]=P(entries[i])+8;
            entries[i][0]=P(commands[i])+4;
        }
        Call(0x408d00,{P(stage)});Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),v,s,0});
        U blank[0x88/4]{};
        Check(Call(0x6fb070,{},{P(blank)})==P(blank));
        Check(Word(P(blank)+0x34)==Word(P(blank)+0x38) && Word(P(blank)+0x48)==Word(P(blank)+0x4c));
        for (U off=0x68;off<=0x80;off+=4) Check(!Word(P(blank)+off));
        Call(0x6d3e00,{},{P(blank)});
    }
    ~Original() {
        parent.Drop();Call(0x408570,{},{P(thread)});Call(0xb5a800,{0,grid});
        Call(0x712270,{},{P(actor)});
        for (U a:{v+8,P(brain)}) Call(0x4fb400,{},{a});
        Word(0x18ca52c)=0;
    }
    void Start(const Trial& t) {
        Word(v+0x318)=t.State();Word(v+0x31c)=0;
        Word(P(bp)+0x7fc)=t.capacity;
        p=Call(0x6a7240,{},{v});Word(v+0x864)=p;
        Byte(p+0x19)=t.Teleport();
        if (t.mode==4 || t.mode==5) Call(0x6a6a90,{0,p},{beacon.Obj()});
        U members[count]{},set[10]{};
        Word(P(set))=Word(P(set)+4)=P(set);
        for (U j=0;j<t.n;++j) {
            auto& a=t.passengers[j];
            U b=P(cargo[j]);Word(b)=0x135aef0;
            std::memcpy(reinterpret_cast<void*>(b+0xb0),a.size,16);
            Word(b+0x7f8)=a.slots;Word(b+0x7f4)=Bits(j%2?1:-1);
            units[j]=unit32::Unit{};
            U u=units[j].Obj();
            Word(u+0x19c)=b;Word(u+0x198)=10+j;Word(u+0x1ac)=s;Word(u+0xa0)=Bits(1);
            Word(u+0xb0)=Bits(a.x);Word(u+0xb4)=Bits(a.y);Word(u+0xb8)=Bits(a.z);
            Word(u+0x35c)=a.skip==1?7:5;Byte(u+0x18d)=a.skip==2;Byte(u+0x1a9)=a.skip==3;
            if (a.skip==4) Word(u+0x784)=beacon.Obj()+4;
            Word(u+0x318)=(a.skip==5?1u<<7:a.skip==6?1u<<14:0) |
                          (a.wait==1?1u<<22:a.wait==2?1u<<8:0);
            Word(u+0x75c)=P(queues[j%3==0]);nav[j].id=j;Word(u+0x858)=P(&nav[j]);
            members[j]=u+8;
        }
        set[2]=set[5]=P(members);set[3]=set[4]=P(members+t.n);
        if (t.Waiting()) {
            Call(0x6a44b0,{0,p},{P(set)});Word(p+0x118)=P(&waiting);
        }
        task=Call(0x6fb660,{},{P(&parent),P(set)});
        Check(task && Word(task)==0x136a55c && thread[4]==task);
    }
    void Sync(U n) { for (U j=0;j<n;++j) Word(units[j].Obj()+0x75c)=P(queues[0]); }
    void Members(U set) {
        U first=Word(set+8),last=Word(set+12);
        Show((last-first)/4);
        for (;first!=last;first+=4) Show(Word(Word(first)+0x190));
    }
    void Snapshot() {
        Show(Word(task+0x24));Show((Word(task+0x38)-Word(task+0x34))/12);
        for (U c=Word(task+0x34);c!=Word(task+0x38);c+=12) { Show(Word(Word(c)+0x194));Show(Word(c+8)); }
        Members(task+0x40);
        for (U off=0x68;off<0x80;off+=4) Show(Word(task+off));
        Show(Byte(task+0x80));Show(Byte(task+0x81));State();
    }
    void State() {
        Show(Word(v+0x318));Show(Word(v+0x31c));
        for (U off=0x8b4;off<0x8c4;off+=4) Show(Word(v+off));
        Show(Word(p+0x30));Show(Word(p+0x28));Show(Byte(p+0x110));Show(Call(0x6a44a0,{0,p})!=0);
        Members(p+0x88);Members(p+0xe8);
        for (U f:{0x6a4470,0x6a4af0}) {
            U copy[10]{};
            Call(f,{0,p},{P(copy)});Members(P(copy));Call(0x62ab00,{0,0,0,0,P(copy)});
        }
    }
    int Execute() { return int(Call(0x6fc010,{0,task})); }
    void Finish(U end) {
        if (end==2 || end==3) Word(task+0x7c)=end==2?299:300;
        if (end>=4) {
            Word(p+0xf4)=Word(p+0xf0);
            if (end==5) Call(0x6a44d0,{0,p});
        }
    }
    void Drop(const Trial& t) {
        Call(0x6fb420,{0,task},{1});Check(thread[4]==P(&parent));
        Show(parent.result);State();
        for (U j=0;j<t.n;++j) Show(Word(units[j].Obj()+0x784)==v+4);
        Call(0x6a6a90,{0,p},{0});Call(0x6a6cd0,{0,p},{1});
        Word(v+0x864)=Word(v+4)=0;
        Check(!vm.Top() && Word(head)==head);Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace cmdload
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(cmdload::Log));
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220}) Call(f);
    int result=cmdload::Run<cmdload::Original>(argc,argv);
    scripttask32::Finish();return result;
}
