#include "command_build.h"
#include "../cmdsync_fixture.h"

namespace cmdsync {
using bvser32::Word;
using bvser32::Reader;
using bvser32::Writer;
using cmdlist32::Bind;
static U type;
inline unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
struct Agent { U data[0x90/4]{}; };
struct Navigator {
    U data[0x80/4]{0x136593c};
    void Clear() { Call(0x660730,{0,P(this)}); }
    void Set(U value) { Call(0x660700,{0,P(this)},{value}); }
    U Get() { U value=0;Check(Call(0x660710,{0,P(this)},{P(&value)})==P(&value));return value; }
};
static Agent* first;
static void __stdcall Leave(Agent* agent) {
    Show(0x100+U(agent-first));Word(P(agent)+0x44)=0;
}

struct Original {
    const Data& d;
    unit32::Unit units[4];
    U simBlock[0xb70/4]{0x1381b24},sim=P(simBlock);
    Agent agents[4];
    Navigator nav[4];
    U data[0xb0/4]{},group=P(data),owner[3]{group,0,1},other[3]{P(other),0,1};
    U order[11]{},slots[2]{},members[4]{},stage[5]{},thread[7]{},result{};
    cmdlist32::Command cmd;
    command32::Task parent{};
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0x1072880,0x10728a0,0xb661b0}) Call(f);
        type=bptest::Describe(0x1548854,0x34);
        U buf[13]{},ref[2]{};
        unit32::Unit blank;
        Check(Call(0x6e00a0,{0,0,0,0,P(buf)})==P(buf));
        Check(buf[0]==0x1369b60 && !buf[7]);
        buf[7]=blank.Obj();Call(0x6e02b0,{},{P(buf)});
        Call(0x6e0700,{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==type);
        buf[7]=blank.Obj();Call(0x6e0760,{},{P(buf)});
        Call(0x6e06e0,{},{0});
        bptest::ReleaseType(type);
        HookJump(0xb379e0,reinterpret_cast<void*>(Leave));
    }
    static void Finish() { Call(0x10a9310);Call(0x10a92b0);cmdbuild32::Finish(); }
    explicit Original(const Data& input):d(input) {
        first=agents;
        Word(0x18ca52c)=sim;Word(sim+0x920)=d.tick;
        slots[0]=cmd.Addr()+4;order[4]=P(slots);order[5]=order[6]=P(slots+2);
        Word(units[0].Obj()+0x75c)=P(order);
        U n=0;
        for (U i=0;i<4;++i) {
            auto u=units[i].Obj();Word(u+0x1ac)=sim;Word(u+0x198)=i+10;
            Word(u+0x768)=P(agents+i);Word(u+0x858)=P(nav+i);
            Word(P(agents+i)+0x44)=P(owner);
            nav[i].Clear();Check(nav[i].Get()==~0u);
            if (i==0 || (d.Mask()>>(i-1)&1)) members[n++]=u+8;
        }
        Word(cmd.Addr()+0x100)=P(members);Word(cmd.Addr()+0x104)=P(members+n);
        Byte(group+0xa)=0xf7;Byte(group+0xae)=d.flags;
        Call(0x6e0050,{group,d.previous});
        Call(0x6e0070,{group},{U(d.n%3==1)});
        if (!d.First()) Word(P(agents)+0x44)=0;
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),units[0].Obj(),sim,0});
    }
    ~Original() {
        parent.Drop();Call(0x408570,{},{P(thread)});
        Word(0x18ca52c)=0;
    }
    void Step(U task) {
        Show(Call(0x6e0220,{0,task}));
        Show(Word(task+0x24));Show(Byte(group+10));Show(Call(0x6e0060,{group}));
        Show(Byte(group+0xae));Show(Call(0x6e0090,{group})&255);Show(nav[0].Get());
    }
    void Run() {
        U p=d.Parent()?P(&parent):0,u=units[0].Obj();
        U task=Call(0x6e0530,{},{p,u,sim,P(d.p)});
        Check(task && Word(task+0x1c)==u && Word(task+0x20)==sim);
        Check(Word(task+0x28)==(p?P(&parent.result):0));
        Check(Word(task+12)==(p?P(thread):0));
        U cell=Word(task+0x30);Show(cell);
        Word(task+0x24)=d.InitialState();
        for (U i=1;i<4;++i) {
            if (d.states[i-1]==0) nav[i].Clear();
            else if (d.states[i-1]==1) nav[i].Set(cell);
            else if (d.states[i-1]==2) nav[i].Set(cell^0x10000);
            else Word(P(agents+i)+0x44)=P(other);
        }
        Step(task);
        for (U i=1;i<4;++i) nav[i].Set(cell);
        Step(task);
        Word(sim+0x920)=d.tick+1;
        Step(task);Step(task);
        Call(0x6e00b0,{0,task},{1});
        Check(!Call(0x660720,{0,P(nav)}) && thread[4]==P(&parent));
    }
    static U New() {
        U ref[2]{};
        Call(0x6e0650,{},{P(ref)});Check(ref[0] && ref[1]==type);
        return ref[0];
    }
    template<class A> void Roots(A& a,bool read,U task) {
        Bind(a,read,units[0].Obj(),cmdqueue32::unitType);
        Bind(a,read,sim,cmdbuild32::simType);
        Bind(a,read,P(&result),cmdbuild32::resultType);
        Bind(a,read,task,type);
    }
    void Save(FILE* file) {
        U t=New();
        Word(t+0x1c)=units[0].Obj();Word(t+0x20)=sim;
        Word(t+0x28)=P(&result);Word(t+0x2c)=d.n%4;
        Word(t+0x24)=d.n%3;Word(t+0x30)=Packed(d.n);
        {
            Writer w(file);Roots(w,false,t);
            if (d.n%3==1) Call(0x6e0480,{},{P(&w),t,0,0});
            else if (d.n%3==2) Call(0x6e0a50,{0,0,0,0,0,P(&w)},{t});
            else w.Write(type,reinterpret_cast<void*>(t));
        }
        Call(0x6e06e0,{},{t});
    }
    void Load(FILE* file) {
        U t=New();
        {
            Reader r(file);Roots(r,true,t);
            if (d.n%3==1) Call(0x6e0470,{},{P(&r),t,0,0});
            else if (d.n%3==2) Call(0x6e09f0,{P(&r),t});
            else r.Read(type,reinterpret_cast<void*>(t));
        }
        Check(Word(t+0x1c)==units[0].Obj() && Word(t+0x20)==sim);
        Check(Word(t+0x28)==P(&result) && Word(t+0x2c)==d.n%4);
        Check(Word(t+0x24)==d.n%3 && Word(t+0x30)==Packed(d.n));
        Call(0x6e06e0,{},{t});
    }
};
} // namespace cmdsync
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdsync::Cases<cmdsync::Original>(argc,argv,"cmdsync32.tmp");
}
