#include "command_build.h"
#include "entity_set.h"
#include "../patrolser_fixture.h"

namespace patrolser {
using bvser32::Word;
using bvser32::Lookup;
using bvser32::Reader;
using bvser32::Writer;
using cmdlist32::Bind;
static U type,command,nav;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    unit32::Unit unit;
    unit32::Entity member;
    U raw[0xb70/4]{0x1381b24};
    U u=unit.Obj(),sim=P(raw);
    U parent=cmdbuild32::NewChild(),result=0;
    cmdlist32::Command cmd;
    Original() { Word(u+0x1ac)=sim; }
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0xb5d550,0xb6fe20,0xb703a0,0x1067e10,0x1067e30,0x1067f30,0x1067f50,
                  0x49c500,0x49c880,0x106de80,0x106dea0,0x665300,0x665360}) Call(f);
        entityset32::Register();
        for (U f:{0x10736d0,0x10736f0,0x1073730,0x1073770,0xb661b0}) Call(f);
        type=bptest::Describe(0x1548e20,0xe8);
        command=Lookup(0x15576c8);
        nav=Lookup(0x1543034);
        Check(command && nav && Word(type+0x18)==0x6ecbc0 && Word(type+0x50)==0x6eebd0);
        Check(Word(type+0x14)==0x6ecc70 && Word(type+0x1c)==0x6ecc60);
        Check(Call(0x6ef330)==Lookup(0x1548e44));
        bptest::ReleaseType(type);
        Call(0x6eebd0,{},{0});
    }
    static void Finish() {
        for (U f:{0x10a9770,0x10a9740,0x10a9710,0x10a96b0}) Call(f);
        entityset32::Release();
        for (U f:{0x10a6010,0x10a5b90,0x10a5b80,0x109d490,0x109d430,0x109d2e0,0x109d2d0}) Call(f);
        cmdbuild32::Finish();
    }
    struct Task {
        U ptr=0;
        cmdqueue32::Ring channel,steering;
        explicit Task(U n) {
            U ref[6]{0,0,0,0,0,1};
            if (n%2) Call(Word(type+0x18),{},{0,0,0,P(ref)});
            else Call(0x6ecbd0,{0,0,0,0,0,P(ref)});
            Check(ref[0] && ref[1]==type && ref[4]==1 && ref[5]==1);
            ptr=ref[0];
            U adjusted[2]{};
            Check(Call(0x6eec00,{ptr,0,0,0,P(adjusted)})==P(adjusted));
            Check(adjusted[0]==ptr && adjusted[1]==type);
        }
        ~Task() {
            Call(0x6eebd0,{},{ptr});
            Check(channel.next==&channel && steering.next==&steering);
        }
        cmdqueue32::Ring& Link(U offset) { return *reinterpret_cast<cmdqueue32::Ring*>(ptr+offset); }
    };
    template<class A> void Roots(A& a,Task& task,bool reading) {
        Bind(a,reading,u,cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        Bind(a,reading,parent,cmdbuild32::built);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
        Bind(a,reading,member.Obj(),Lookup(0x1543018));
        Bind(a,reading,task.ptr,type);
    }
    void Save(FILE* file,U n) {
        Task task(n);
        U p=task.ptr;
        Values data(n);
        Word(p+0x1c)=u;Word(p+0x20)=sim;Word(p+0x24)=n&3;
        Word(p+0x28)=P(&result);Word(p+0x2c)=n%4;
        Word(p+0x48)=n&1?parent:0;Word(p+0x4c)=n&2?cmd.Addr():0;
        std::memcpy(reinterpret_cast<void*>(p+0x50),data.goal,36);
        Word(p+0x74)=floats::Bits(Radius(n));
        for (int i=0;i<3;++i) Byte(p+0x78+i)=(n>>(i+2))&1;
        std::memcpy(reinterpret_cast<void*>(p+0x7c),data.box,60);
        Word(p+0xb8)=n*5912317;
        for (U i=0;i<n%8;++i) {
            U e=i%3==0?member.Obj():i%3==1?unit.Entity():0;
            U ptr=Word(p+0xcc);
            Call(0x634a90,{p+0xc8},{ptr,P(&e),P(&e)+4});
        }
        if (n&32) task.Link(0x34).Add(task.channel);
        if (n&64) task.Link(0x40).Add(task.steering);
        Writer w(file);Roots(w,task,false);
        if (n%3==1) Call(0x6ecc70,{},{P(&w),p,0,0});
        else if (n%3==2) Call(0x6ef0b0,{P(&w)},{p});
        else w.Write(type,reinterpret_cast<void*>(p));
        w.Write(command,&task.channel);
        w.Write(nav,&task.steering);
    }
    void Load(FILE* file,U n) {
        Task task(n);
        U p=task.ptr;
        Reader r(file);Roots(r,task,true);
        if (n%3==1) Call(0x6ecc60,{},{P(&r),p,0,0});
        else if (n%3==2) Call(0x6eef60,{P(&r)},{p});
        else r.Read(type,reinterpret_cast<void*>(p));
        Check(Word(p+0x1c)==u && Word(p+0x20)==sim && Word(p+0x28)==P(&result));
        Check(Word(p+0x24)==(n&3) && Word(p+0x2c)==n%4);
        Check(Word(p+0x48)==(n&1?parent:0) && Word(p+0x4c)==(n&2?cmd.Addr():0));
        Values(n).CheckData(reinterpret_cast<void*>(p+0x50),reinterpret_cast<void*>(p+0x7c));
        Check(Word(p+0x74)==(n%17?floats::Bits(Radius(n)):0x7fc12345u));
        for (int i=0;i<3;++i) Check(Byte(p+0x78+i)==((n>>(i+2))&1));
        Check(Word(p+0xb8)==n*5912317 && Word(p+0xcc)-Word(p+0xc8)==4*(n%8));
        for (U i=0;i<n%8;++i)
            Check(Word(Word(p+0xc8)+4*i)==(i%3==0?member.Obj():i%3==1?unit.Entity():0));
        r.Read(command,&task.channel);
        r.Read(nav,&task.steering);
        Check(task.channel.next==((n&32)?&task.Link(0x34):&task.channel));
        Check(task.steering.next==((n&64)?&task.Link(0x40):&task.steering));
    }
};
} // namespace patrolser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdmoveser::Cases<patrolser::Original>(argc,argv,"patrolser32.tmp");
}
