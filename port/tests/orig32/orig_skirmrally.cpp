#include "skirm_idle.h"
#include "ai_marker.h"
#include "command_queue.h"
#include "sim_unit_map.h"
#include "../skirmrally_fixture.h"

namespace skirmrally {
using namespace platoon32;

struct Original : skirmidle::Original {
    static inline Original* active;
    alignas(8) U sim[0xaf0/4]{},commands[0xcd0/4]{};
    U u=units[0].Obj(),db=P(commands),map[8]{},heights[3]{0,129,129};
    marker32::Utility markers{P(sim)};
    unitmap32::DB<1> entities;
    cmdqueue32::Queue primary{u};
    category32::Category empty{};
    U wakes=0;
    static void __thiscall Wake(void*) { ++active->wakes; }
    U dispatchVt[2]{0,P(reinterpret_cast<void*>(Wake))},dispatch=P(dispatchVt);
    static U __thiscall Lookup(void*,const char*) { return P(&active->empty); }
    explicit Original(Trial t) : skirmidle::Original(t) {
        active=this;
        auto* army=world.army;
        std::memcpy(sim,world.sim.data,sizeof world.sim.data);
        self.At(0xcc)=P(sim);army[0x268/4]=P(sim);army[0x194/4]=1;
        utility[2]=P(sim);
        map[0]=P(heights);
        sim[0x8d0/4]=P(map);sim[0x8f4/4]=markers.obj;sim[0x9d0/4]=db;
        sim[0xae8/4]=sim[0xaec/4]=P(sim)+0xae8;
        entities.nodes[0].key=1;entities.nodes[0].value=units[0].Entity();
        std::memcpy(world.db,&entities,12);
        Call(0xb7f3f0,{P(sim)+0x58});
        Check(Call(0x7eb8f0,{},{db,P(sim)})==db);
        world.sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        empty.Init();
        empty.helper=P(&world.sim.rules);
        bp[1]=P(&world.sim.rules);
        Word(u+0x1ac)=P(sim);
        Word(u+0xb0)=Bits(t.X());Word(u+0xb4)=Bits(5000);Word(u+0xb8)=Bits(t.Z());
        Word(u+0x738)=t.Capable() ? ~0u:0;
        Word(u+0x758)=t.Moving()?P(this):0;
        Word(u+0x75c)=P(&primary);
        Word(u+0x84c)=P(&dispatch);
        base[0xa0/4]=Bits(12);base[0xa4/4]=Bits(-5);base[0xa8/4]=Bits(12);
        engineers.pad[0x24/4]=engineers.pad[0x20/4];
        t.Put([&](float x,float y,float z){ markers.Put(3,x,y,z,"rally"); });
    }
    ~Original() {
        Call(0x7eb9a0,{},{db});
        empty.Reset();
        active=nullptr;
    }
    void Run() {
        Call(0x79a620,{u});
        auto size=primary.values.Size();
        Value(wakes);Value(size);Value(Word(db+12));
        Check(size<=1);
        if (size) {
            U cmd=primary.values.At(0);
            for (U j=0;j<6;++j) Value(Word(cmd+0x98+4*j));
            Call(0x7fafc0,{},{P(&primary)});
            Call(0x7f3070,{0,cmd},{1});
        }
        Check(!Word(db+12));
    }
};
} // namespace skirmrally

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    unit32::RegisterUnits(false);
    for (unsigned f:{0x107eb90,0x107ed30,0x1083d40,0x107cb20,0x107cb40,0x107cb80,0x107cc50,
                     0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(f);
    return skirmrally::Cases<skirmrally::Original>(argc,argv);
}
