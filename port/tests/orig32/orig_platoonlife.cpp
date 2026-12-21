#include "platoon.h"
#include "../platoonlife_fixture.h"

namespace platoonlife {
using namespace platoon32;
static unsigned warnings=0;
static void __cdecl Missing(const char* text,...) {
    Check(!std::strcmp(text," can't find Platoon, using CPlatoon directly"));
    ++warnings;
}
struct Original {
    script32::State vm;
    World world;
    Brain self;
    U stage[5]{};
    unit32::Unit units[count];
    U bp[3][0x60/4]{};
    U object=0,pool=0;

    Original() {
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(world.army);
        self.At(0xcc)=P(&world.sim);
        self.At(0xf0)=P(stage);
        Call(0x408d00,{P(stage)});
        world.army[0x26c/4]=P(&self);
        world.sim.data[0x8dc/4]=P(vm.wrapper);
        for (U j=0;j<3;++j) {
            Word(P(bp[j])+32)=15;
            Assign(P(bp[j])+8,ids[j]);
        }
        pool=Call(0x80edf0,{0,P(world.army)},{P("Base"),P("Disabled")});
        Check(pool && world.list[0]==pool && Word(pool+0x100));
        Assign(pool+0xa0,"ArmyPool");
        Check(Call(0x8424a0,{0,0,0,0,pool},{0,P("None")}));
        Set(vm.Get(),reinterpret_cast<U*>(pool+0x20),"pool");
        blueprint32::Run(vm,"invalid()");
        for (U j=0;j<count;++j) {
            U p=units[j].Obj();
            Word(p+0x198)=Id(j);
            Word(p+0x19c)=P(bp[Kind(j)]);
            Call(0x8421d0,{},{pool,p});
        }
        Call(0x408ec0,{0,P(stage)});
    }
    ~Original() {
        for (auto& data:bp) Call(0x4034a0,{0,P(data)+8});
        self.At(0xf0)=0;
        Call(0x408d40,{},{P(stage)});
    }
    void Create(U i) {
        for (U j=0;j<count;++j) {
            U p=units[j].Obj(),state=State(j,i);
            Word(p+0x18c)=U(state==1)+(U(state==2)<<8);
            Word(p+0x1a8)=U(state==3)<<8;
        }
        blueprint32::Run(vm,"create("+std::to_string(i)+")");
        std::printf("%s ",Result(vm).c_str());
        Check(world.army[0x2c4/4]==P(world.list+2));
        object=world.list[1];
        Check(object && Word(object+0x34)==P(&world.sim) && Word(object+0x128)==P(world.army));
        Check(std::strcmp(Text(object+0x68),patterns[i%4])==0);
        Assign(object+0xa0,"Test Group");
        Call(0x408ec0,{0,P(stage)});
    }
    void Change(const char* name) { Call(0x841670,{},{object,P(name)}); }
    void Examine() {
        std::printf("%s/%s ",Text(object+0x68),Text(object+0x84));
        for (U a=Word(object+0x38);a<Word(object+0x3c);a+=4) {
            U squad=Word(a);
            std::printf("%u.%s.",Word(squad+0x28),Text(squad+0x2c));
            for (U p=Word(squad+8);p<Word(squad+12);p+=4) std::printf("%x,",Word(Word(p)+0x190));
        }
        std::printf(" %u %d %d ",world.LinkCount(),taskcounts32::Count(0x8497c0),taskcounts32::Count(0x901310));
    }
    void Finish(U i) {
        blueprint32::Run(vm,"finish("+std::to_string(i)+")");
        std::printf("%s ",Result(vm).c_str());
        Call(0x408ec0,{0,P(stage)});
        Check(world.army[0x2c4/4]==P(world.list+1));
        Check(world.LinkCount()==1 && taskcounts32::Count(0x8497c0)==1 && taskcounts32::Count(0x901310)==1);
        for (auto& u:units) Check(Word(u.Obj()+0x888)==pool);
    }
    void DestroyPool() {
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Missing));
        blueprint32::Run(vm,"fallback()");
        Check(warnings==1);
        for (auto& u:units) Call(0x80f1d0,{0,P(world.army)},{u.Obj()});
        Set(vm.Get(),reinterpret_cast<U*>(pool+0x20),"pool");
        Call(0x80f0a0,{0,P(world.army)},{P("ArmYPool")});
        Call(0x408ec0,{0,P(stage)});
        Check(world.army[0x2c4/4]==P(world.list));
        Check(!world.LinkCount() && !taskcounts32::Count(0x8497c0) && !taskcounts32::Count(0x901310));
        blueprint32::Run(vm,"assert(not brain:PlatoonExists(pool)); assert(not brain:MakePlatoon({'a','b'}))");
    }
};
} // namespace platoonlife

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);
    if (Call(0x84a9a0)!=0x1577dcc) return 3;
    Call(0x107ed30);
    aibrain32::Bind(0x106d140,0x106d1d0);
    aibrain32::Describe();
    return platoonlife::Run<platoonlife::Original>(argc,argv);
}
