#include "build_actor.h"
#include "sim_spawn.h"
#include "spatial_entities.h"
#include "../mobilebuild_fixture.h"

namespace mobilebuild {
struct Driver : OriginalBuild {
    spatial32::Space space{32,32};
    U settings[2]{P(var),0},instant[2]{P(vt),0};
    U memory[18]{},count=0,shape[19]{};
    U outputMethods[2]{0,P(reinterpret_cast<void*>(Enabled))},output=P(outputMethods);
    static inline Driver* current=nullptr;
    static bool __thiscall Enabled(void*) { return true; }
    static U __thiscall Lookup(Rules* r,const char* name) {
        if (!std::strcmp(name,"RECLAIMABLE") || !std::strcmp(name,"INVULNERABLE") ||
            !std::strcmp(name,"FERRYBEACON") || !std::strcmp(name,"PODSTAGINGPLATFORM")) return P(r->cat[0]);
        return Rules::Lookup(r,name);
    }
    static U __thiscall Find(void*,U id) {
        Check(!std::strcmp(reinterpret_cast<const char*>(id+4),"seed"));
        Show(0xa01);
        return P(current->bp[2]);
    }
    static U __stdcall Construct(U allocation,spawn32::Creation* c) {
        auto& d=*current;
        Check(c->army==P(&d.army) && c->builder==d.b && c->flag24 && c->flag25 && c->mode==1);
        Check(c->bp==P(d.bp[Seed(d.n)?2:1]));
        Check(d.count<18);d.memory[d.count++]=allocation;
        Show(0x100+c->flag30);
        Show(Bits(c->pose[4]));Show(Bits(c->pose[5]));Show(Bits(c->pose[6]));
        Show(Bits(c->pose[0]));
        return d.n%23==1 && d.count==1 ? 0:d.t;
    }
    static U __cdecl Guard(U task,U target) {
        Check(task==current->task && Word(target)==1 && Word(target+4)==current->guards[1].Entity()+4);
        Show(0xa00);return 0;
    }
    static U __cdecl Rally(U sim,U list,U order,U clear) {
        Check(sim==current->s && Word(order+12)==2 && Word(order+16)==2 && clear==1);
        Check(Word(list+12)==Word(list+8)+4 && Word(Word(list+8))==current->t+8);
        Show(0xa02);Show(Word(order+24));Show(Word(order+28));Show(Word(order+32));return 0;
    }
    explicit Driver(const Sample& q):OriginalBuild(q) {
        current=this;
        settings[1]=P(instant);instant[1]=bool(n&4);
        Word(0x18d8b80+12)=1;Word(s+0x9fc)=P(settings);Word(s+0xa00)=P(settings)+8;
        Word(0x18ca52c)=s;
        rules.methods[50]=P(reinterpret_cast<void*>(Lookup));
        rules.methods[15]=P(reinterpret_cast<void*>(Find));
        map[2]=map[3]=0;map[4]=map[5]=32;
        army.methods[44]=0x80b780;Byte(P(&army)+0x30c)=1;
        Call(0xb7f3f0,{s+0x58});
        bp[1][0xdc/4]=0x10202;
        bp[1][0x7ac/4]=1;
        bp[1][0x7b4/4]=n&1;
        bp[1][0x78c/4]=Bits(Size(n));bp[1][0x790/4]=Bits(2);
        bp[1][0xd4/4]=Bits(.25f);
        bp[1][0x75c/4]=Bits(1);
        if (n%25==3) bp[1][0x7b0/4]=2;
        if (Seed(n)) String(P(bp[1])+0x634,"seed");
        bp[0][0x528/4]=Bits(Reach(n));
        Byte(P(bp[0])+0x555)=(n&2) && n%11==0;
        if (n%7==4) Word(b+0x768)=0;
        Byte(P(command)+0x14b)=1;
        if (n%6==2) command[0xe8/4]=command[0xec/4]=Bits(-1);
        if (n%3==0) Word(t+0x85c)=P(&output);
        Word(t+0xb0)=Bits(19);Word(t+0xb4)=Bits(4);Word(t+0xb8)=Bits(18);
        Check(!vm.Run(seedTrace));
        if (Crowd(n)) {
            U p=guards[1].Entity();
            Word(p+0x194)=P(bp[1]);
            Byte(p+0x184)=SameSite(n);
            float pos[]{X(n),0,Z(n)},sphere[]{X(n),0,Z(n),.9f},zero[3]{};
            float box[]{X(n)-1,-1,Z(n)-1,X(n)+1,1,Z(n)+1};
            std::memcpy(reinterpret_cast<void*>(p+0x24c),box,sizeof box);
            Word(p+0x1d4)=Call(0x531110,{0,P(sphere),P(zero)},{P(shape)});
            space.Add(p,0x100);space.Update(p,pos,box);
        }
        std::memcpy(db.data()+1,space.grid,sizeof space.grid);
    }
    ~Driver() {
        if (Crowd(n)) space.Remove(guards[1].Entity());
        for (U i=0;i<count;++i) Call(0xefe003,{},{memory[i]});
        Word(0x18ca52c)=0;
        current=nullptr;
    }
    void New() {
        float point[]{X(n),4,Z(n)},rotation[]{.8f,0,.6f,0},rally[]{3,4,5};
        if (n%6==0) std::memset(rally,0,sizeof rally);
        task=Call(0x6c2d80,{},{P(&parent),P(bp[1]),P(point),P(rotation),P(rally)});
        Check(Word(task)==0x1369110 && Word(task+0x7c)==P(command));
        Check(Word(task+0x3c)==b && Word(task+0x28)==P(&parent.result));
        Check(Word(thread+0x10)==task && Word(P(command)+0x34)==task+0x34);
    }
    void Retarget() {
        Call(0x4087f0,{thread});Word(thread+0x14)=4;
        Word(P(command)+0x124)=2;Word(P(command)+0x130)=Bits(12);
        Word(P(command)+0x134)=Bits(1);Word(P(command)+0x138)=Bits(17);
        Call(0x6c2ad0,{0,task+0x30},{1});
        Show(0x990);
    }
    int Execute(U tick) {
        arm.ready=tick!=4 || n%4!=0;
        Byte(b+0x363)=tick==4 && n%5==1;
        Byte(b+0x365)=tick==5 && n%5==2;
        int result=int(Call(0x6c1d60,{0,task}));
        MoveChild();
        return result;
    }
    void Drop() {
        Call(0x6c0f10,{0,task},{1});task=0;
        Check(Word(P(command)+0x34)==P(command)+0x34);
    }
    void Inspect() {
        if (task) {
            Show(Word(task+0x24));Show(Word(task+0xb4)==t+4);
            Show(Word(task+0x84));Show(Word(task+0x88));Show(Word(task+0x8c));
            Show(Word(task+0xac));Show(Word(task+0xb0));
            Show(Word(task+0xc4));Show(Word(task+0xc8));Show(Word(task+0xdc));
            Show(Byte(task+0x78));Show(Word(task+0x50));
        }
        Show(parent.result);Show(Byte(P(command)+0x14b));
        Show(Word(b+0x8b4));Show(Word(b+0x8c0));Show(Byte(b+0x9b3));
        ChildState();
    }
};
// The native command admission rejects upgrades on these zero-capability
// seed units. Capture the precise x86 order before that boundary.
extern "C" void CheckSeed(U order,U list,U sim,U clear) {
    auto& d=*Driver::current;
    Check(sim==d.s && clear==1 && Word(order+12)==29 && Word(order+0x50)==P(d.bp[1]));
    Check(Word(list+12)==Word(list+8)+4 && Word(Word(list+8))==d.t+8);
}
static __attribute__((naked)) void Issue() {
    asm volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %edx\n\tpushl %ecx\n\t"
                 "call _CheckSeed\n\taddl $16,%esp\n\txorl %eax,%eax\n\tret");
}
} // namespace mobilebuild
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    spatial32::Prepare();
    Call(0x1074bb0); // initialize the distance limit used by 0x701f40
    HookJump(0x7958b0,reinterpret_cast<void*>(mobilebuild::Driver::Construct));
    HookJump(0x6e48f0,reinterpret_cast<void*>(mobilebuild::Driver::Guard));
    HookJump(0x7ff010,reinterpret_cast<void*>(mobilebuild::Issue));
    HookJump(0x7ff410,reinterpret_cast<void*>(mobilebuild::Driver::Rally));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    int result=mobilebuild::Cases<mobilebuild::Driver>(argc,argv);
    scripttask32::Finish();
    return result;
}
