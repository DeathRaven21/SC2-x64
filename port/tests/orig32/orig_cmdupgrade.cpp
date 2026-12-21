#include "build_progress.h"
#include "commandtask.h"
#include "sim_spawn.h"
#include "../cmdupgrade_fixture.h"

namespace cmdupgrade {
struct Navigator {
    U* vt;
    U methods[9]{};
    Navigator():vt(methods) { methods[8]=P(reinterpret_cast<void*>(Abort)); }
    static void __thiscall Abort(Navigator*,bool flag) { Show(0x50+flag); }
};
struct Driver : Original {
    Navigator nav;
    command32::Task parent{};
    U task=0;
    U occupancy[0x50178/4]{};
    U settings[2]{P(var),0},instant[2]{P(vt),0};
    U slots[4]{},blocks[2]{P(slots),0};
    U memory[12]{},count=0;
    static inline Driver* current=nullptr;
    Driver(const Sample& q):Original(q) {
        current=this;
        parent.Init();parent.unit=b;parent.sim=s;
        settings[1]=P(instant);instant[1]=bool(n&4);
        Word(0x18d8b80+12)=1;Word(s+0x9fc)=P(settings);Word(s+0xa00)=P(settings)+8;
        Word(s+0x928)=P(occupancy);Word(0x18ca52c)=s;
        Word(s+0xad8)=P(blocks);Word(s+0xadc)=2;
        Word(t+0x198)=0x4321;
        Word(b+0x758)=(n&1)?P(this):0;Word(b+0x858)=(n%7)?P(&nav):0;
        bp[0][0x7b4/4]=1;
        bp[0][0xdc/4]=0x202;
        Word(b+0xb0)=Bits(5);Word(b+0xb4)=Bits(2);Word(b+0xb8)=Bits(3);
        Byte(b+0x9ab)=Byte(t+0x9ab)=1;
        Word(b+0x740)=n%3;Word(t+0x740)=0;
        Word(b+0x330)=Bits(1);
        Word(b+0x36c)=0xf0000000u;
    }
    ~Driver() {
        parent.Drop();
        for (U j=0;j<count;++j) Call(0xefe003,{},{memory[j]});
        Word(0x18ca52c)=0;
        current=nullptr;
    }
    static U __stdcall Construct(U allocation,spawn32::Creation* c) {
        auto& d=*current;
        Check(c->bp==P(d.bp[1]) && c->army==P(&d.army) && c->builder==d.b);
        Check(!c->data[0] && !c->flag24 && c->flag25 && c->mode==1);
        Check(c->pose[4]==5 && c->pose[5]==2 && c->pose[6]==3);
        Check(d.count<12);d.memory[d.count++]=allocation;
        Show(0x100+c->flag30);
        return d.n%19==4?0:d.t;
    }
    void New() {
        task=Call(0x6c35e0,{},{P(&parent),P(bp[1])});
        Check(Word(task)==0x1369164 && Word(task+0x30)==P(bp[1]));
        Check(Word(task+0x1c)==b && Word(task+0x20)==s && Word(task+0x28)==P(&parent.result));
        Check(!std::strcmp(reinterpret_cast<const char*>(task+0x58),"Upgrade"));
    }
    int Execute(U tick) {
        if (tick) std::memcpy(reinterpret_cast<void*>(b+0xcc),reinterpret_cast<void*>(b+0xb0),12);
        Byte(b+0x363)=tick==1 && (n&2);
        Byte(b+0x365)=tick==2 && (n&8);
        Byte(t+0x18d)=tick==2 && n%11==5;
        return int(Call(0x6c32d0,{0,task}));
    }
    void Drop() { Call(0x6c30a0,{0,task},{1});task=0; }
    void Inspect() {
        if (task) {
            Show(Word(task+0x24));Show(Word(task+0x3c)==t+4);Show(Word(task+0x74)==t+4);
        }
        Show(parent.result);Show(Word(b+0x36c));
        Show(Word(b+0x31c));Show(Word(t+0x740));Show(Byte(t+0x18e));
        Show(Byte(b+0x9ab));Show(Byte(t+0x9ab));Show(occupancy[0x50174/4]&1);
        Show(Byte(t+0x1a9));Show(Word(s+0xae4));
        State();
    }
};
} // namespace cmdupgrade
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    HookJump(0x7958b0,reinterpret_cast<void*>(cmdupgrade::Driver::Construct));
    int result=cmdupgrade::Cases<cmdupgrade::Driver>(argc,argv);
    scripttask32::Finish();
    return result;
}
