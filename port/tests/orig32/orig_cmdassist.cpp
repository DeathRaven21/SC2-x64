#include "script_task.h"
#include "unit_runtime.h"
#include "commandtask.h"
#include "../cmdassist_fixture.h"

namespace cmdassist {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Rules {
    U* vt;
    U methods[51]{},empty[8]{};
    static U __thiscall Lookup(Rules* r,const char*) { return P(r->empty); }
    Rules():vt(methods) { methods[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Nav {
    U* vt;
    U goal[3];
    static U __thiscall Goal(Nav* n,U out) {
        std::memcpy(reinterpret_cast<void*>(out),n->goal,12);return out;
    }
    Nav() {
        static U methods[13]{};
        methods[12]=P(reinterpret_cast<void*>(Goal));vt=methods;
    }
};
struct Group {
    U members[count]{},n=0;
    U Fill(U dst) {
        Word(dst)=Word(dst+4)=dst;
        Word(dst+8)=Word(dst+20)=dst+24;Word(dst+12)=dst+24+4*n;Word(dst+16)=dst+40;
        std::memcpy(reinterpret_cast<void*>(dst+24),members,n*4);
        return dst;
    }
};
struct Army {
    U* vt;
    Group group;
    static U __thiscall Collect(Army* a,U dst,U) { return a->group.Fill(dst); }
    Army() {
        static U methods[41]{};
        methods[40]=P(reinterpret_cast<void*>(Collect));vt=methods;
    }
};
struct Transport {
    U* vt;
    Group cargo;
    U blocked=0,denied=0;
    static bool __thiscall Flag(Transport*) { return false; }
    static U __thiscall Cargo(Transport* t,U dst,bool all) { Show(0x50+all);return t->cargo.Fill(dst); }
    static bool __thiscall CanUnit(Transport* t,U u) { return u!=t->blocked; }
    static bool __thiscall CanBP(Transport* t,U b) { return b!=t->denied; }
    static void __thiscall Reset(Transport*) { Show(0x53); }
    static void __thiscall Clear(Transport*) { Show(0x54); }
    static void __thiscall Prune(Transport*) { Show(0x55); }
    Transport() {
        static U methods[45]{};
        methods[2]=methods[3]=P(reinterpret_cast<void*>(Flag));
        methods[4]=P(reinterpret_cast<void*>(Cargo));
        methods[10]=P(reinterpret_cast<void*>(CanUnit));methods[11]=P(reinterpret_cast<void*>(CanBP));
        methods[35]=P(reinterpret_cast<void*>(Reset));methods[36]=P(reinterpret_cast<void*>(Prune));
        methods[42]=P(reinterpret_cast<void*>(Flag));methods[44]=P(reinterpret_cast<void*>(Clear));
        vt=methods;
    }
};
struct Original {
    script32::State vm;
    Rules rules;
    Army army;
    Transport tr;
    U sim[0xb70/4]{},s=P(sim),map[0x1578/4]{},bp[0x940/4]{0x135aef0};
    U db[22]{},head=P(db)+0x18;
    U space[0x50180/4]{},grid=P(space)+0x50160;
    std::uint16_t samples[(side+1)*(side+1)]{};
    U heights[3]{P(samples),side+1,side+1};
    unit32::Unit carrier,units[count];
    Nav nav[count];
    U v=carrier.Obj(),queues[2][12]{},entries[2][2]{},commands[2][0x160/4]{};
    U stage[5]{},thread[7]{},cargo[count][0x940/4]{},task=0;
    command32::Task parent{};
    Original() {
        Check(!vm.Run(script));
        Call(0x4fb060,{},{v+8});
        unit32::SetupEntity(v+8,true);
        scripttask32::Attach(vm,v+8,"carrier");
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(map);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0x9cc)=P(db);Word(head)=Word(head+4)=head;
        Word(s+0x928)=P(space);space[0]=s;Call(0xb5a790,{grid,side},{side});
        map[0]=P(heights);map[4]=map[5]=side;
        Word(P(bp)+0xdc)=0x10302;
        Word(v+0x19c)=P(bp);Word(v+0x198)=1;Word(v+0x1b0)=P(&army);Word(v+0x1ac)=s;
        Word(v+0x75c)=P(queues[0]);
        for (U i=0;i<2;++i) {
            queues[i][4]=P(entries[i]);queues[i][5]=P(entries[i])+8;
            entries[i][0]=P(commands[i])+4;
        }
        Call(0x408d00,{P(stage)});Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),v,s,0});
        U blank[0x68/4]{};
        Check(Call(0x6baa50,{0,0,0,0,P(blank)})==P(blank));
        for (U off=0x30;off<=0x64;off+=4) Check(!Word(P(blank)+off));
        Call(0x6d3e00,{},{P(blank)});
    }
    ~Original() {
        parent.Drop();Call(0x408570,{},{P(thread)});Call(0xb5a800,{0,grid});
        Call(0x4fb400,{},{v+8});Word(0x18ca52c)=0;
    }
    static void Speed(U b,bool fly,float speed,float radius) {
        Byte(b+0x2d6)=fly;Word(b+0x334)=Bits(fly?speed:3);
        Word(b+0x760)=Bits(fly?4:speed);Word(b+0x260)=Bits(radius);
    }
    void Start(const Trial& t) {
        Word(v+0x318)=0x20;Word(v+0x31c)=0;
        Word(v+0x864)=t.transport?P(&tr):0;
        Word(v+0x154)=t.layer;
        Speed(P(bp),t.flight,t.speed,t.radius);
        Word(v+0xb0)=Bits(t.x);Word(v+0xb4)=Bits(2);Word(v+0xb8)=Bits(t.z);
        U c=P(commands[0]);Word(c+0x124)=2;
        Word(c+0x130)=Bits(t.targetX);Word(c+0x134)=Bits(1);Word(c+0x138)=Bits(t.targetZ);
        tr.denied=tr.blocked=0;army.group.n=t.n;tr.cargo.n=t.loaded;
        for (U j=0;j<t.n;++j) {
            auto& a=t.passengers[j];
            U b=P(cargo[j]);Word(b)=0x135aef0;
            Word(b+0xdc)=0x10000+(a.sz<<8)+a.sx;
            Speed(b,a.flight,a.speed,a.radius);
            units[j]=unit32::Unit{};
            U u=units[j].Obj();
            Word(u+0x19c)=b;Word(u+0x198)=10+j;Word(u+0x1ac)=s;Word(u+0xa0)=Bits(1);
            Word(u+0xb0)=Bits(a.x);Word(u+0xb4)=Bits(a.y);Word(u+0xb8)=Bits(a.z);
            Word(u+0x35c)=7;Byte(u+0x18d)=a.skip==1;Byte(u+0x1a9)=a.skip==2;
            Byte(u+0x18c)=a.skip==3;
            if (a.skip==5) Word(u+0x77c)=v+4;
            if (a.skip==6) Word(u+0x784)=v+4;
            if (a.skip==7) tr.blocked=u;
            if (a.skip==8) tr.denied=b;
            Word(u+0x318)=a.states;
            Word(u+0x75c)=P(queues[a.skip==4]);
            nav[j].goal[0]=Bits(a.tx);nav[j].goal[1]=0;nav[j].goal[2]=Bits(a.tz);
            Word(u+0x858)=a.skip==12?0:P(&nav[j]);
            tr.cargo.members[j]=army.group.members[j]=u+8;
        }
        U goal[]{t.gx,t.gz,t.gx+t.w,t.gz+t.h,2,3,4,5,t.layer};
        task=Call(0x6bb700,{},{P(&parent),P(goal)});
        Check(task && Word(task)==0x1368cf8 && thread[4]==task && Word(task+0x30)==P(&parent));
    }
    void Members(U set) {
        U first=Word(set+8),last=Word(set+12);
        Show((last-first)/4);
        for (;first!=last;first+=4) Show(Word(Word(first)+0x190));
    }
    void Snapshot() {
        Show(Word(task+0x24));Show(Byte(task+0x64));Show(Word(v+0x318));
        Show(Word(task+0x3c));Show(Word(task+0x50));Show(Word(task+0x54));
        for (U off=0x58;off<0x64;off+=4) Show(Word(task+off));
    }
    void Select(const Trial& t) {
        for (U j=0;j<t.n;++j) if (Word(units[j].Obj()+0x858))
            Show(Call(0x6babe0,{units[j].Obj()},{task})&255);
        U out[10]{};
        Call(0x6badc0,{},{task,P(out)});Members(P(out));
        Call(0x62ab00,{0,0,0,0,P(out)});
        Show(Byte(task+0x64));
    }
    int Execute(U step) { Word(task+0x24)=step;return int(Call(0x6bb680,{0,task})); }
    void Child(U step) {
        U child=thread[4];
        Show(child!=task);
        if (child==task) return;
        Check(Word(child+0x28)==P(&parent.result));
        if (step==1) {
            Check(Word(child)==0x136a55c);
            Members(child+0x40);Show(Word(child+0x78));
        } else if (step==2) {
            Show(Word(child+0x30));Show(Word(child+0x34));
            Members(child+0x58);Show(Word(child+0xa8)!=0);
        } else {
            Check(Word(child)==0x1369d9c && Word(child+0x54)==P(&parent));
            Show(Word(child+0x58));Show(Word(child+0x5c));
            Show(Byte(child+0x6c));Show(Word(child+0x60)!=0);
        }
        Call(Word(Word(child)),{0,child},{1});Check(thread[4]==task);
    }
    void Drop() {
        U passengerQueues[count][12]{};
        for (U i=0;i<tr.cargo.n;++i) {
            U u=units[i].Obj(),q=P(passengerQueues[i]);
            Word(u+0x75c)=q;
            Word(q)=Word(q+4)=q;Word(q+8)=u;Word(q+0x1c)=2;
        }
        Word(v+0x864)=P(&tr);
        Call(0x6baa30,{0,task},{1});Check(thread[4]==P(&parent));
        for (U i=0;i<tr.cargo.n;++i) { Show(passengerQueues[i][7]);Show(passengerQueues[i][10]); }
        Show(parent.result);Show(Word(v+0x318));
        Word(v+0x864)=0;Check(!vm.Top() && Word(head)==head);
    }
};
} // namespace cmdassist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220}) Call(f);
    int result=cmdassist::Run<cmdassist::Original>(argc,argv);
    scripttask32::Finish();return result;
}
