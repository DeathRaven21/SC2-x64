#include "script_task.h"
#include "unit_runtime.h"
#include "sim_spawn.h"
#include "commandtask.h"
#include "../cmdferry_fixture.h"

namespace cmdferry {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
using spawn32::Capture;
struct Category {
    U words[8]{},bits=0;
    explicit Category(U mask):bits(mask) {
        words[4]=P(&bits);words[5]=P(&bits)+4;
    }
};
struct Rules {
    U* vt;
    U methods[51]{},reply=0;
    Category land{1},air{2},beacon{4},factory{2},commander{64},yes{1},no{0};
    bool can=false;
    static U __thiscall Lookup(Rules* r,const char* key) {
        if (!std::strcmp(key,"LAND")) return P(&r->land);
        if (!std::strcmp(key,"TRANSPORTATION")) return P(&r->air);
        if (!std::strcmp(key,"FACTORY")) return P(&r->factory);
        if (!std::strcmp(key,"FERRYBEACON")) return P(&r->beacon);
        if (!std::strcmp(key,"COMMAND")) return P(&r->commander);
        if (!std::strcmp(key,"CANTRANSPORTCOMMANDER")) return P(r->can?&r->yes:&r->no);
        return P(&r->no);
    }
    static U __thiscall Find(Rules* r,U key) {
        Check(!std::strcmp(reinterpret_cast<char*>(key+4),"target"));Show(0xf0);return r->reply;
    }
    Rules():vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));methods[15]=P(reinterpret_cast<void*>(Find));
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
    Group group,air;
    U transport=0;
    static U __thiscall Collect(Army* a,U dst,U cat) {
        return (cat==a->transport?a->air:a->group).Fill(dst);
    }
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
    static bool __thiscall CanBP(Transport* t,U b) { Show(b?0xc1:0xc0);return b && b!=t->denied; }
    static bool __thiscall Storage(Transport* t,U b) { return b!=t->denied; }
    static void __thiscall Reset(Transport*) { Show(0x53); }
    static void __thiscall Clear(Transport*) { Show(0x54); }
    static void __thiscall Prune(Transport*) { Show(0x55); }
    Transport() {
        static U methods[45]{};
        methods[2]=methods[3]=P(reinterpret_cast<void*>(Flag));
        methods[4]=P(reinterpret_cast<void*>(Cargo));
        methods[10]=P(reinterpret_cast<void*>(CanUnit));methods[32]=P(reinterpret_cast<void*>(Storage));methods[11]=P(reinterpret_cast<void*>(CanBP));
        methods[35]=P(reinterpret_cast<void*>(Reset));methods[36]=P(reinterpret_cast<void*>(Prune));
        methods[42]=P(reinterpret_cast<void*>(Flag));methods[44]=P(reinterpret_cast<void*>(Clear));
        vt=methods;
    }
};
struct Builder {
    U* vt;
    U methods[9]{},list[4]{};
    static U __thiscall Commands(Builder* b) { return P(b->list); }
    Builder():vt(methods) { methods[8]=P(reinterpret_cast<void*>(Commands)); }
};
struct Original {
    script32::State vm;
    Rules rules;
    Army army;
    Transport tr,second;
    Builder builder;
    U sim[0xb70/4]{},s=P(sim),map[0x1578/4]{},bp[8][0x940/4]{};
    U db[22]{},head=P(db)+0x18;
    U space[0x50180/4]{},grid=P(space)+0x50160;
    std::uint16_t samples[(side+1)*(side+1)]{};
    U heights[3]{P(samples),side+1,side+1};
    unit32::Unit units[8];
    U v=units[0].Obj(),f=units[1].Obj(),b=units[2].Obj(),l=units[3].Obj();
    U queues[4][12]{},entries[4][8]{},commands[9][0x17c/4]{};
    U stage[5]{},thread[7]{},task=0;
    command32::Task parent{};
    Original() {
        Check(!vm.Run(script));
        Call(0x4fb060,{},{v+8});unit32::SetupEntity(v+8,true);
        scripttask32::Attach(vm,v+8,"carrier");
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(map);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0x9cc)=P(db);Word(head)=Word(head+4)=head;
        Word(s+0x928)=P(space);space[0]=s;Call(0xb5a790,{grid,side},{side});
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        map[0]=P(heights);map[4]=map[5]=side;
        for (U j=0;j<8;++j) {
            U u=units[j].Obj(),p=P(bp[j]);
            Word(p)=0x135aef0;Word(p+0xdc)=0x10302;Word(p+0x5c)=j;
            Word(u+0x19c)=p;Word(u+0x198)=j<4?j+1:j+6;
            Word(u+0x1b0)=P(&army);Word(u+0x1ac)=s;Word(u+0xa0)=Bits(1);
        }
        Word(P(bp[0])+0x28c+24)=15;
        Word(v+0x75c)=P(queues[0]);Word(f+0x75c)=P(queues[2]);Word(l+0x75c)=P(queues[1]);
        Word(f+0x85c)=P(&builder);Word(v+0x864)=P(&tr);Word(l+0x864)=P(&second);
        for (U j=0;j<4;++j) queues[j][4]=queues[j][5]=P(entries[j]);
        entries[3][0]=P(commands[0])+4;entries[3][2]=P(commands[8])+4;queues[3][5]+=16;
        Word(P(commands[8])+0x98)=24;
        army.transport=P(&rules.air);army.air.members[0]=l+8;army.air.n=1;
        Capture::Install(b);
        Call(0x408d00,{P(stage)});Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),v,s,0});
    }
    ~Original() {
        parent.Drop();Call(0x408570,{},{P(thread)});Call(0xb5a800,{0,grid});
        Call(0x4fb400,{},{v+8});Word(0x18ca52c)=0;
    }
    void Start(const Trial& t) {
        rules.can=t.CarriesCommander();rules.reply=t.mode==Spawn?P(bp[2]):0;
        rules.commander.bits=64|(t.Commander(0)?16:0);
        bool named=t.mode==Spawn || t.mode==Missing;
        std::memcpy(reinterpret_cast<void*>(P(bp[0])+0x290),named?"target":"",named?7:1);
        Word(P(bp[0])+0x28c+20)=named?6:0;
        Word(P(bp[0])+0x350)=Bits(t.Radius());
        tr.blocked=tr.denied=second.denied=0;
        Word(v+0x318)=0x20;Word(v+0x31c)=t.Flags();
        Word(v+0xb0)=Bits(t.X(0)+(t.StartFar()?8.f:1.f));Word(v+0xb4)=Bits(2);Word(v+0xb8)=Bits(t.Z(0));
        for (auto u:{f,b,l}) {
            Word(u+0xb0)=Bits(t.X(0));Word(u+0xb4)=Bits(5);Word(u+0xb8)=Bits(t.Z(0));
            Byte(u+0x18d)=0;
        }
        Word(l+0x79c)=t.Factory()?f+4:0;
        Word(l+0x318)=(t.Following() || t.SignalOrder()?0x200000:0)|(t.LeaderMoving()?4:0);
        Call(0x630860,{P(commands[0])+0x160,0,0,0,t.mode==Direct?b:0});
        Call(0x630860,{P(commands[4])+0x160,0,0,0,t.Match()?b:0});
        for (U j=0;j<8;++j) {
            U c=P(commands[j]);
            Word(c+0x124)=2;Word(c+0x98)=t.OrderType(j%4);
            Word(c+0x130)=Bits(t.X(j));Word(c+0x134)=Bits(1);Word(c+0x138)=Bits(t.Z(j));
        }
        for (U k=0;k<2;++k) {
            queues[k][5]=queues[k][4]+8*t.RouteSize();
            for (U j=0;j<t.RouteSize();++j)
                entries[k][2*j]=t.Null(j)?0:P(commands[j+k*4])+4;
        }
        builder.list[1]=queues[1][4];builder.list[2]=builder.list[3]=queues[1][5];
        army.group.n=count;tr.cargo.n=t.Loaded();
        for (U j=0;j<count;++j) {
            U u=units[j+4].Obj(),skip=t.Filter(j),blue=P(bp[j+4]);
            Byte(u+0x18d)=skip==1;Byte(u+0x1a9)=skip==2;Byte(u+0x18c)=skip==3;
            Word(u+0x318)=t.State(j);Word(u+0x35c)=7;Word(u+0x784)=skip==5?v+4:0;
            if (skip==8) tr.blocked=u;
            if (skip==9) tr.denied=blue;
            if (skip==12) second.denied=blue;
            Word(u+0x75c)=P(queues[t.Pending(j)?3:2]);Word(u+0x774)=t.Pending(j)?f+4:0;
            Word(u+0x78c)=t.Target(j)?units[t.Target(j)].Obj()+12:0;
            tr.cargo.members[j]=army.group.members[j]=u+8;
        }
        queues[2][5]=queues[2][4];
        if (t.Factory() && t.seed%4!=1) {
            Word(P(commands[7])+0x98)=t.seed%4==3?2:9;
            Word(P(commands[7])+0x5c)=t.seed%4==2?0:P(bp[4]);
            entries[2][0]=P(commands[7])+4;
            queues[2][5]+=8;
        }
        U guarded=units[t.Guard()].Obj();
        float start[]{t.X(0),5,t.Z(0)};
        task=t.DirectOrder()?Call(0x6dead0,{},{P(&parent),P(start)}):
                             Call(0x6deb30,{},{P(&parent),guarded});
        Check(task && Word(task)==0x1369ab0 && thread[4]==task && Word(task+0x30)==P(&parent));
        if (t.mode==Expired) Word(l+0x318)=0;
        if (t.Lost()) Byte(guarded+0x18d)=1;
        Show(Capture::calls);
        if (Capture::calls) {
            auto& c=Capture::last;
            Check(c.army==P(&army) && c.bp==P(bp[2]) && !c.builder && !c.mode &&
                  c.flag24 && !c.flag25 && c.flag30);
            for (float x:c.pose) Show(Bits(x));
        }
        Show(Word(P(commands[0])+0x160)==b+4);
    }
    void Members(U set) {
        U first=Word(set+8),last=Word(set+12);
        Show((last-first)/4);
        for (;first!=last;first+=4) Show(Word(Word(first)+0x190));
    }
    void Snapshot() {
        Show(Word(task+0x24));Show(Word(task+0x34));Show(Byte(task+0x38));
        Show(Word(v+0x318));Show(Word(v+0x31c));
        for (U x=0x3c;x<0x48;x+=4) Show(Word(task+x));
        for (U k:{0x48,0x50,0x58}) {
            U head=Word(task+k);
            Show(head?Word(head+0x194):0);
        }
    }
    void Select(const Trial&) {
        U out[10]{};
        Call(0x6dd720,{},{task,P(out)});Members(P(out));
        Call(0x62ab00,{0,0,0,0,P(out)});
        if (Word(task+0x50)) Show(Call(0x6ddb60,{},{task})&255);
    }
    int Execute(U step,U index) {
        Word(task+0x24)=step;Word(task+0x34)=index;
        return int(Call(0x6de770,{0,task}));
    }
    void Child(U step) {
        U child=thread[4];
        Show(child!=task);
        if (child==task) return;
        Check(Word(child+0x28)==P(&parent.result));
        if (step==0) {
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
    U Phase() const { return Word(task+0x24); }
    int Beat() { return int(Call(0x6de770,{0,task})); }
    static void __thiscall AbortMove(U,bool stop) { Show(0xb0+stop); }
    void Drop(bool abort) {
        U vt[9]{},nav=P(vt);
        vt[8]=P(reinterpret_cast<void*>(AbortMove));
        if (abort) Word(v+0x858)=P(&nav);
        Call(0x6dd0b0,{0,task},{1});Word(v+0x858)=0;Check(thread[4]==P(&parent));
        Show(parent.result);Show(Word(v+0x318));Show(Word(v+0x31c));
        Call(0x630860,{P(commands[0])+0x160});
        Call(0x630860,{P(commands[4])+0x160});
        Capture::Reset();
        Check(!vm.Top() && Word(head)==head && !Word(b+4) && !Word(l+4) && !Word(f+4));
        Call(0x46f8c0,{},{vm.Get(),P("events")});
        std::printf("%s",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("events=''"));
    }
};
} // namespace cmdferry
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220}) Call(f);
    int result=cmdferry::Run<cmdferry::Original>(argc,argv);
    scripttask32::Finish();return result;
}
