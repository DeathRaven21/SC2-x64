#include "build_progress.h"
#include "command_queue.h"
#include "commandtask.h"
#include "sim_spawn.h"
#include "../factorybuild_fixture.h"

namespace factorybuild {
struct Source {
    U fields[0x70/4]{0x1364dcc};
    U links[orderCount][2]{};
    cmdlist32::Command commands[orderCount];
    void Init(U n,U k) {
        fields[0x64/4]=P(links);fields[0x68/4]=P(links+RallySize(n,k));
        for (U j=0;j<RallySize(n,k);++j) {
            U c=P(commands+j);
            Word(c+0x40)=101+10*k+j;Word(c+0x98)=types[j];
            Word(c+0xf8)=Word(c+0xfc)=c+0xf8;
            Word(c+0x100)=Word(c+0x104)=Word(c+0x10c)=c+0x110;
            Word(c+0x108)=c+0x120;
            if ((n+j)%7) { links[j][0]=c+4;Word(c+4)=P(links[j]); }
        }
    }
};
struct Driver : Original {
    command32::Task parent{};
    U task=0;
    U settings[2]{P(var),0},instant[2]{P(vt),0};
    U memory[17]{},count=0,agent[0x100/4]{},pose=0,controller=P(&pose);
    U hooks[2]{0,P(reinterpret_cast<void*>(Wake))},wake=P(hooks);
    Source sources[2];
    cmdqueue32::Queue output{t};
    static inline Driver* current=nullptr;
    static void __thiscall Wake(void*) {}
    static inline U loads=0;
    static void __cdecl Reject(U order,U list,U sim,bool clear) {
        Check(sim==current->s && !clear);
        Check(Word(order+12)==24 && Word(order+16)==1);
        Check(Word(list+12)==Word(list+8)+4 && Word(Word(list+8))==current->t+8);
        int choice=-1;
        for (int k=0;k<3;++k) if (current->n&(1u<<k)) {
            if (choice<0) choice=k;
            if (!(current->n&(8u<<k))) { choice=k;break; }
        }
        Check(choice>=0 && Word(order+20)==(current->n%13==8?100u:0x5678u));
        ++loads;
    }
    Driver(const Sample& q):Original(q) {
        current=this;
        parent.Init();parent.unit=b;parent.sim=s;
        settings[1]=P(instant);instant[1]=bool(n&4);
        Word(0x18d8b80+12)=1;Word(s+0x9fc)=P(settings);Word(s+0xa00)=P(settings)+8;
        army.methods[44]=0x80b780;Byte(P(&army)+0x30c)=1;
        Call(0xb7f3f0,{s+0x58});
        Word(t+0x198)=0x4321;Word(b+0x198)=0x5678;
        auto category=[](U p,bool match) {
            U set=p+8;
            Word(set+8)=Word(set+20)=set+24;
            Word(set+12)=set+(match?28:24);Word(set+16)=set+32;Word(set+24)=match?2:0;
        };
        category(P(&army)+0x1c0,n%17!=2);category(P(bp[0])+0x578,n%11!=5);
        category(b+0x698,n%21==9);
        Word(b+0x82c)=P(&controller);
        bp[0][0xb4/4]=Bits(6);
        if (n&32) String(P(bp[0])+0x4b8,"missing");
        Word(b+0x1b4)=Bits(1);Word(b+0x1c4)=Bits(4);Word(b+0x1c8)=Bits(6);Word(b+0x1cc)=Bits(8);
        Word(b+0x740)=n%3;Word(t+0x740)=0;
        Word(t+0x75c)=P(&output);Word(t+0x84c)=P(&wake);
        Byte(P(command)+0x14b)=1;
        Word(b+0x758)=n%9==4?P(this):0;Word(t+0x758)=n%9?P(this):0;
        Word(t+0x768)=n%8?P(agent):0;Byte(P(agent)+0x80)=8;
        for (U k=0;k<2;++k) {
            if (n%(k+11)) Word((k?guards[0].Obj():b)+0x85c)=P(sources+k);
            sources[k].Init(n,k);
        }
        for (U j=0;j<3;++j) {
            U g=guards[j].Obj();
            Word(g+0x198)=100+j;
            if (n&(1u<<j)) Word(g+0x318)|=1u<<21;
            if (n&(8u<<j)) Word(g+0x318)|=1u<<2;
        }
        if (n%13==8) {
            Word(b+0x79c)=guards[0].Obj()+4;
            Word(guards[0].Obj()+0x79c)=b+4;
            Word(guards[0].Obj()+0x7b8)=P(guardsList+2);Word(guards[0].Obj()+0x7bc)=P(guardsList+4);
        }
    }
    ~Driver() {
        output.Reset();
        parent.Drop();
        for (U j=0;j<count;++j) Call(0xefe003,{},{memory[j]});
        current=nullptr;
    }
    static U __stdcall Construct(U allocation,spawn32::Creation* c) {
        auto& d=*current;
        Check(c->bp==P(d.bp[1]) && c->army==P(&d.army) && c->builder==d.b);
        Check(!c->data[0] && !c->flag24 && c->flag25 && c->mode==1);
        Check(d.count<17);d.memory[d.count++]=allocation;
        Show(0x100+c->flag30);
        Show(Bits(c->pose[4]));Show(Bits(c->pose[5]));Show(Bits(c->pose[6]));
        return d.n%19==4?0:d.t;
    }
    void New() {
        U c=n&1?P(command):0,u=n&2?guards[0].Obj():0;
        task=Call(0x6c5940,{},{P(&parent),P(bp[1]),c,u});
        Check(Word(task)==0x1369204 && Word(task+0x30)==P(&parent) && Word(task+0x34)==P(bp[1]));
        Check(Word(task+0x78)==(u?u+4:0) && Byte(task+0x84)==bool(c) && Word(task+0x88)==(c?c+4:0));
        Check(Word(task+0x1c)==b && Word(task+0x20)==s && Word(task+0x28)==P(&parent.result));
        Check(!std::strcmp(reinterpret_cast<const char*>(task+0x5c),"FactoryBuild"));
    }
    int Execute(U tick) {
        if (tick==1 && n%13==1) Call(0x630860,{task+0x88});
        if (Word(task+0x24)==2 && n%11==6) Word(task+0x2c)=2;
        if (tick%4==3) Word(b+0x318)|=1u<<13;
        else Word(b+0x318)&=~(1u<<13);
        Byte(b+0x363)=tick==0 && (n&2);
        Byte(b+0x365)=tick==1 && (n&8);
        Byte(t+0x18d)=tick==2 && n%11==5;
        return int(Call(0x6c5350,{0,task}));
    }
    void Forward() { Call(n&1?0x6c5110:0x6c4f00,{0,task},{t}); }
    void Drop() { Call(0x6c4cd0,{0,task},{1});task=0; }
    void Inspect() {
        if (task) { Show(Word(task+0x24));Show(Word(task+0x40)==t+4); }
        Show(parent.result);Show(Byte(P(command)+0x14b));
        Show(Word(t+0x740));Show(Byte(t+0x18e));
        Show(Byte(P(agent)+0x80));Show(output.values.Size());
        for (U j=0;j<output.values.Size();++j) Show(Word(output.values.At(j)+0x40));
        State();
    }
};
// Admission rejects all transport orders in these no-capability fixtures.
extern "C" void CheckLoad(U order,U list,U sim,bool clear) {
    Driver::Reject(order,list,sim,clear);
}
static __attribute__((naked)) void Issue() {
    asm volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %edx\n\tpushl %ecx\n\t"
                 "call _CheckLoad\n\taddl $16,%esp\n\tret");
}
} // namespace factorybuild
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    HookJump(0x7958b0,reinterpret_cast<void*>(factorybuild::Driver::Construct));
    HookJump(0x7ff010,reinterpret_cast<void*>(factorybuild::Issue));
    int result=factorybuild::Cases<factorybuild::Driver>(argc,argv);
    if (argc>1 && std::atoi(argv[1])>=512) factorybuild::Check(factorybuild::Driver::loads>0);
    scripttask32::Finish();
    return result;
}
