#include "platoon.h"
#include "ai_occupancy.h"
#include "../platoon_transport_fixture.h"

namespace ptransport {
using namespace platoon32;
struct Original {
    static inline Original* current=nullptr;
    World world;
    category32::Category cargo{},gates{},exp{},empty{};
    unit32::Unit units[actors];
    buildcheck::Blueprint types[actors];
    U carriers[actors][14]{};
    Platoon team,pool;
    static U __thiscall Lookup(void*,const char* name) {
        if (!std::strcmp(name,"TRANSPORTATION")) return P(&current->cargo);
        if (!std::strcmp(name,"TELEPORTATION")) return P(&current->gates);
        if (!std::strcmp(name,"EXPERIMENTAL")) return P(&current->exp);
        return P(&current->empty);
    }
    static U Float(float x) { U v;std::memcpy(&v,&x,4);return v; }
    explicit Original(Case c) {
        current=this;
        auto sim=P(&world.sim);
        world.sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        Word(sim+0x920)=c.Tick();
        for (auto* s:{&cargo,&gates,&exp,&empty}) s->Init();
        team.Init(world,"p","AI","pattern");
        pool.Init(world,c.Pool()?"ArmyPool":"Other","AI","pattern");
        for (int i=0;i<actors;++i) {
            auto bp=types[i].Obj();
            Word(bp)=0x135aef0;
            Word(bp+0x5c)=c.Ordinal(i);Word(bp+0x7f8)=c.Size(i);
            Word(bp+0x24c)=Float(c.Range(i));Word(bp+0x664)=Float(c.Cooldown(i));
            if (c.Transport(i)) cargo.Add(c.Ordinal(i));
            if (c.Gate(i)) gates.Add(c.Ordinal(i));
            if (c.Experimental(i)) exp.Add(c.Ordinal(i));
            auto u=units[i].Obj();
            Word(u+0x198)=1+i;Word(u+0x19c)=bp;Word(u+0x1ac)=sim;Word(u+0x1b0)=P(world.army);
            Word(u+0x18c)=c.Dead(i)?256:0;Word(u+0x30c)=c.Last(i);
            auto p=c.Place(i);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&p,12);
            if (c.HasTransport(i)) {
                carriers[i][0]=0x1368974;carriers[i][13]=c.Slots(i);
                Word(u+0x864)=P(carriers[i]);
            }
            bool inPool=i<c.Count();
            Call(0x8421d0,{0,0,0,0,0,inPool?0u:4u},{inPool?pool.Obj():team.Obj(),u});
        }
    }
    ~Original() {
        for (auto* s:{&cargo,&gates,&exp,&empty}) s->Reset();
        current=nullptr;
    }
    int Slots(int n) { return int(Call(0x9077d0,{0,P(world.army)},{U(n)})); }
    bool Can() { return Call(0x907dd0,{0,team.Obj()})&255; }
    U Gate(Point p) {
        auto u=Call(0x907ff0,{},{team.Obj(),Float(p.x),Float(p.y),Float(p.z)});
        return u?Word(u+0x198):0;
    }
};
} // namespace ptransport
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();platoon32::Register();
    int result=ptransport::Cases<ptransport::Original>(argc>1?std::atoi(argv[1]):1024);
    Call(0x10b1060);Call(0x10b0fa0);
    return result;
}
