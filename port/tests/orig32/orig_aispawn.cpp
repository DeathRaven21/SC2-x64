#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "sim_spawn.h"
#include "sim_unit_map.h"
#include "../aispawn_fixture.h"

namespace aispawn {
using namespace aibrain32;
using spawn32::Capture;
struct Original {
    script32::State vm;
    Sim sim,context;
    Brain self;
    U army[0x310/4]{0x137c9bc};
    unitmap32::DB<1> db;
    buildcheck::World world;
    buildcheck::Blueprint target;
    unit32::Unit created;
    category32::Category hydro{};
    U queries=0,prev=0;
    static inline Original* current=nullptr;
    static U __thiscall Lookup(void*,const char* key) {
        Check(!std::strcmp(key,"HYDROCARBON"));
        ++current->queries;
        return P(&current->hydro);
    }
    void Add(U type,gpg::Rect2i rect) { Call(0x5e89d0,{0,P(world.resources)},{type,P(&rect)}); }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(army);
        self.At(0xcc)=P(&sim);
        army[2]=2;
        army[0x268/4]=P(&sim);
        army[0x26c/4]=P(&self);
        sim.data[0x9cc/4]=P(&db);
        sim.rules.reply=context.rules.reply=target.Obj();
        context.data[0x8d4/4]=P(world.resources);
        context.data[0x8d0/4]=P(world.terrain.map);
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        hydro.Init();
        hydro.helper=P(&sim.rules);
        hydro.Add(33);
        Get(P(vm.wrapper),created.words+10,"created");
        prev=Word(Word(vm.Get())+0x22c);
        Word(Word(vm.Get())+0x22c)=P(&sim);
        Check(Call(0xecd710,{},{vm.Get()})==P(&sim));
        Capture::Install(created.Obj());
        Deposits(*this);
    }
    ~Original() {
        Word(Word(vm.Get())+0x22c)=prev;
        Release(created.words+10);
        hydro.Reset();
        current=nullptr;
    }
    void Step(U i,const Board& board) {
        Word(Word(vm.Get())+0x22c)=P(i&8 ? &context:&sim);
        sim.rules.lookup.clear();
        context.rules.lookup.clear();
        queries=0;
        army[0x30c/4]=Ignore(i);
        world.Begin(sim.data,target,board);
        world.Sync();
        target.data[0x5c/4]=Ordinal(i);
        target.data[0x650/4]=placement::Bits(1);
        blueprint32::Run(vm,Script(i));
        const auto& c=Capture::last;
        if (Capture::calls) Check(c.army==P(army) && c.bp==target.Obj() && !c.builder && !c.data[0]);
        Output(i,queries,sim.rules.lookup+"/"+context.rules.lookup,Result(vm),Capture::calls,c.pose,c.flag24,c.flag25,c.mode,c.flag30);
        Capture::Reset();
    }
};
} // namespace aispawn
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x106d0b0);
    aibrain32::Describe();
    return aispawn::Cases<aispawn::Original>(argc>1 ? std::atoi(argv[1]):512);
}
