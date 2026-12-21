#include "skirm_idle.h"
#include "ai_marker.h"
#include "../skirmjoin_fixture.h"

namespace skirmjoin {
using namespace platoon32;
struct Original : skirmidle::Original {
    static inline Original* active;
    Trial data;
    marker32::Utility markers{P(&world.sim)};
    U other[0xc4/4]{},blueprints[Count][0x800/4]{};
    unsigned char cells[4096]{};
    U grid[4]{64|(64u<<16),0,0,P(cells)},ptr=P(grid),holder=P(&ptr);
    U catalog[4]{0,P(&holder),P(&holder)+4,P(&holder)+4},owner=P(catalog);
    U deposits[4]{0,P(points),P(points+3),P(points+3)};
    U resourceVT[4]{},service=P(resourceVT);
    category32::Category extract{};
    static U __thiscall Get(void*) { return P(active->deposits); }
    static U __thiscall Lookup(void*,const char* key) {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return P(&active->extract);
    }
    static U __thiscall Parse(void*,category32::Category* out,const char* key) {
        Check(!std::strcmp(key,"STRUCTURE -FACTORY"));
        out->Init();
        out->helper=P(&active->world.sim.rules);
        for (U j=0;j<Count;++j) if (active->data.Structure(j)) out->Add(44+j);
        return P(out);
    }
    explicit Original(Trial d) : skirmidle::Original(d,false),data(d) {
        active=this;
        auto& sim=world.sim;
        Word(0x18ca52c)=P(&sim);
        sim.data[0x8f4/4]=markers.obj;
        sim.data[0x92c/4]=P(&owner);
        sim.data[0x8d4/4]=P(&service);
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        resourceVT[3]=P(reinterpret_cast<void*>(Get));
        extract.Init();
        extract.helper=P(&sim.rules);
        for (U j=0;j<Count;++j) {
            if (d.Extractor(j)) extract.Add(44+j);
            auto* b=blueprints[j];
            b[1]=P(&sim.rules);b[8]=15;
            Assign(P(b)+8,d.Name(j));
            b[0x5c/4]=44+j;b[0xdc/4]=0x202;
            U u=units[j].Obj();
            Word(u+0x19c)=P(b);
            Word(u+0x18c)=d.State(j)==0 ? 256:0;
            Word(u+0x1a8)=d.State(j)==1 ? 256:0;
            Word(u+0xb0)=Bits(d.X(j));Word(u+0xb4)=Bits(987);Word(u+0xb8)=Bits(d.Z(j));
        }
        for (auto* b:{base,other}) {
            Check(Call(0x91d580,{},{P(b)})==P(b));
            b[0x34/4]=P(&self);b[0x38/4]=P(&factories);b[0x3c/4]=P(&engineers);
            b[0xa0/4]=Bits(12);b[0xa4/4]=Bits(-100);b[0xa8/4]=Bits(12);
            b[0xac/4]=Bits(b==base ? d.Radius():20.f);
            b[0x9c/4]=d.Limit();b[0xb0/4]=1;
            if (b!=base || !d.Redirect()) {
                b[0x84/4]=P(points);b[0x88/4]=b[0x8c/4]=P(points+3);
            }
        }
        node.value=P(other);
    }
    ~Original() {
        for (auto* b:{base,other}) {
            b[0x38/4]=b[0x3c/4]=0;
            b[0x84/4]=b[0x88/4]=b[0x8c/4]=0;
            Call(0x91d620,{},{P(b)});
        }
        extract.Reset();
        Word(0x18ca52c)=0;
        active=nullptr;
    }
    void Complete(U j) { Call(0x91de10,{},{P(base),units[j].Obj()}); }
    void Extra(U mode) {
        if (mode) Call(0x91f3f0,{P(base),0,0,0,0,units[0].Obj()});
        else Call(0x94ed40,{0,0,0,0,units[0].Obj(),P(&factories)});
    }
    void Counts() {
        for (auto* b:{base,other}) {
            Value(b[0x90/4]);Value(b[0x98/4]);Value(b[0xb0/4]&255);
            for (auto& unit:units) Value(Call(0x91f290,{0,unit.Obj(),0,0,0,P(b)}));
        }
        for (auto& unit:units) {
            U u=unit.Obj(),owner=Word(u+0x880);
            Value(owner==P(base) ? 1:owner==P(other) ? 2:0);
            Value(Call(0x94dec0,{u,0,0,0,P(&engineers)})&255);
            Value(Call(0x94ea80,{u,0,0,0,P(&factories)})&255);
        }
        Value(engineers.count);
    }
};
} // namespace skirmjoin

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);Call(0x107ed30);
    return skirmjoin::Cases<skirmjoin::Original>(argc,argv);
}
