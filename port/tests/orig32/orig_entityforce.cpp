#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../entityforce_fixture.h"
#include <vector>

namespace entityforce {
using namespace aibrain32;
struct Original {
    script32::State vm;
    unit32::Unit actor;
    alignas(8) U blip[0x768/4]{};
    U sim[0xb70/4]{},army[0x200/4]{},bodies[2][24]{};
    U agents[Count][0x100/4]{},stats[0x38/4]{};
    std::vector<U> layer=std::vector<U>(0x28080/4);
    U planner[2]{1,P(layer.data())},handle=P(planner),buffer[Count+1]{},previous;
    Original() {
        Describe();
        Apply(vm);
        blueprint32::Run(vm,init);
        for (U e:{actor.Entity(),P(blip)}) {
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,e==actor.Entity());
            if (e==P(blip)) Word(e)=0x136715c;
            scripttask32::Attach(vm,e,e==actor.Entity()?"actor":"blip");
            Word(e+0x1a4)=P(sim);
            Word(e+0xa8)=Word(e+0xb0)=Bits(40);
        }
        Word(actor.Entity()+0x1a8)=P(army);
        Word(P(blip)+0x2cc)=actor.Obj()+4;
        for (U j=0;j<3;++j) {
            U set=P(army)+0xe0+0x20*j;
            Word(set+8)=P(members[j]);Word(set+12)=P(members[j]+2);
        }
        Word(P(sim)+0x930)=P(&handle);
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),P(sim)});
        Call(0xb58b20,{0,P(layer.data())});
        stats[0]=Bits(.25f);
        for (U i=0;i<Count;++i) {
            U a=P(agents[i]);
            Word(a+8)=P(stats);Word(a+0xa0)=1;
            Call(0xb58af0,{a+0xb4});
            Word(a+0xd0)=a;
            Word(a+0xcc)=masks[i];
            Call(0xb35fb0,{a,0,0,0,0,0,Bits(x[i]),Bits(z[i])});
            Call(0xb41a00,{0,0,0,0,a},{P(planner)});
        }
        buffer[0]=P(buffer+Count+1);
        Word(0x18f2854)=Word(0x18f2858)=P(buffer+1);
    }
    ~Original() {
        Word(0x18f2854)=Word(0x18f2858)=0;
        Call(0xecd720,{},{vm.Get(),previous});
        for (U e:{actor.Entity(),P(blip)}) Call(0x4fb400,{},{e});
    }
    void Prepare(const Case& c) {
        for (U i=0;i<2;++i) {
            U e=i?P(blip):actor.Entity(),body=P(bodies[i]);
            Word(e+0x2a4)=(c.index+i)%7 ? body:0;
            Word(body+4)=Bits(c.mass);
            std::memcpy(bodies[i]+8,c.offset,12);
            std::memcpy(bodies[i]+11,c.position,12);
            std::memcpy(bodies[i]+14,c.rotation,16);
            std::memcpy(bodies[i]+18,c.motion,24);
        }
        for (auto& a:agents) a[0x98/4]=a[0x9c/4]=0;
    }
    void Step(const std::string& chunk) {
        blueprint32::Run(vm,chunk);
        for (auto& b:bodies) floats::Print(*reinterpret_cast<U(*)[6]>(b+18));
        for (auto& a:agents) floats::Print(*reinterpret_cast<U(*)[2]>(a+0x98/4));
    }
};
} // namespace entityforce
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    for (unsigned f:{0x106f210,0x1067a50,0x1067a70,0xb661b0,0x10783e0,0x1070280,
                     0x77b6a0,0x77b950,0x77bd70,0x77bfb0,0x1080340,0x1080350}) Call(f);
    return entityforce::Run<entityforce::Original>(argc,argv);
}
