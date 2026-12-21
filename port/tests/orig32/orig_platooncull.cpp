#include "platoon.h"
#include "../platoon_cull_fixture.h"

namespace platooncull {
using namespace platoon32;
struct Original {
    script32::State vm;
    World world;
    Brain self;
    U stage[5]{};
    unit32::Unit actors[units];
    U queue[units][8]{},entry[units][2]{};
    U pool,army=P(world.army);
    static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
    U Make(const char* name) {
        auto p=Call(0x80edf0,{0,army},{P("Base"),P(name)});
        Check(p!=0);
        Byte(p+0x12d)=0;
        return p;
    }
    Original() {
        Apply(vm);
        blueprint32::Run(vm,setup);
        self.Attach(vm,"brain");
        self.At(0x34)=army;self.At(0xcc)=P(&world.sim);self.At(0xf0)=P(stage);
        Call(0x408d00,{P(stage)});
        Word(army+0x26c)=P(&self);world.sim.data[0x8dc/4]=P(vm.wrapper);
        pool=Make("pool");Assign(pool+0xa0,"ArmyPool");
        Check(Call(0x8424a0,{0,0,0,0,pool},{0,P("None")}));
        Call(0x408ec0,{0,P(stage)});
    }
    ~Original() {
        Call(0x80f0a0,{0,army},{P("ArmyPool")});
        Call(0x408ec0,{0,P(stage)});
        self.At(0xf0)=0;
        Call(0x408d40,{},{P(stage)});
        Check(!world.LinkCount() && !taskcounts32::Count(0x8497c0));
    }
    void Case(U n) {
        blueprint32::Run(vm,"result=''");
        U group=Make("group");
        if (Named(n)) Assign(group+0xa0,"Test Group");
        Byte(group+0x12d)=Automatic(n);
        for (U i=0;i<Count(n);++i) Make(std::to_string(i).c_str());
        if (!Empty(n)) for (U i=0;i<units;++i) {
            auto u=actors[i].Obj(),state=State(n,i);
            Word(u+0x198)=42+i;Byte(u+0x18d)=state==1;
            Word(u+0x75c)=state==2 ? 0 : P(queue[i]);
            queue[i][4]=P(entry[i]);queue[i][5]=queue[i][4]+(state==3 ? 0:8);
            entry[i][0]=state==4 ? 0 : P(entry[i])+4;
            Call(0x8421d0,{0,0,0,0,0,Kind(n,i)},{group,u});
        }
        Call(0x408ec0,{0,P(stage)});
        std::printf("%u ",Call(0x848fb0,{0,0,0,0,0,group})&255);
        for (U p=Word(group+0x38);p!=Word(group+0x3c);p+=4)
            std::printf("%u",Call(0x840a40,{},{Word(p)})&255);
        Call(0x80f2e0,{},{army});
        Call(0x408ec0,{0,P(stage)});
        U count=(Word(army+0x2c4)-Word(army+0x2c0))/4;
        Check(count==1 || (count==2 && world.list[1]==group));
        std::printf(" %u %u %s ",count,world.LinkCount(),Result(vm).c_str());
        for (auto& unit:actors) {
            auto p=Word(unit.Obj()+0x888);
            std::printf("%u",p==0?0:p==pool?1:p==group?2:3);
        }
        if (count==2) Call(0x80efd0,{0,army},{group});
        for (auto& unit:actors) Call(0x80f1d0,{0,army},{unit.Obj()});
        Call(0x408ec0,{0,P(stage)});
        Check(world.LinkCount()==1 && taskcounts32::Count(0x8497c0)==1);
    }
};
} // namespace platooncull
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);Call(0x107ed30);
    aibrain32::Bind(0x106d140,0x106d1d0);
    return platooncull::Run<platooncull::Original>(argc,argv);
}
