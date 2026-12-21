#pragma once
#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "../creation_site.h"

namespace sitetest {
using aibrain32::Word;
struct Original {
    aibrain32::Sim sim;
    buildcheck::World world;
    buildcheck::Blueprint target,bp[2];
    category32::Category upgrades{};
    unit32::Unit units[nUnits],excluded;
    U shapes[nUnits][19]{};
    spatial32::List<spatial32::Hit,2> hits;
    U methods[32]{},transport=P(methods);
    U loaded=0,queries=0;
    static inline Original* current=nullptr;
    static U __thiscall Lookup(void*,const char* name) {
        Check(!std::strcmp(name,"UPGRADEMODULE"));
        ++current->queries;
        return P(&current->upgrades);
    }
    static bool __thiscall Contains(void*,unit32::Unit* unit) {
        ++current->loaded;
        return Loaded(U(unit-current->units));
    }
    Original() {
        current=this;
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        upgrades.Init();
        upgrades.helper=P(&sim.rules);
        upgrades.Add(33);
        for (U j=0;j<2;++j) {
            bp[j].data[0xdc/4]=0x000f0202;
            bp[j].data[0xe4/4]=Bits(-50);
            bp[j].data[0xe8/4]=Bits(50);
            bp[j].data[0x5c/4]=32+j;
        }
        for (auto& u:units) {
            Word(u.Obj()+0x1ac)=P(&sim);
            world.Add(u,bp[0]);
        }
        methods[31]=P(reinterpret_cast<void*>(Contains));
        Word(excluded.Obj()+0x864)=P(&transport);
        world.terrain.map[4]=world.terrain.map[5]=dim;
    }
    ~Original() {
        upgrades.Reset();
        for (auto& u:units) world.grid.Remove(u.Entity());
        current=nullptr;
    }
    void Start(U i,const Board& b) {
        queries=loaded=0;
        world.Begin(sim.data,target,b);
        for (U j=0;j<nUnits;++j) {
            U f=Flags(i,j);
            auto p=Position(i,j);
            auto& u=units[j];
            Word(u.Obj()+0x18c)=((f&3)==3) ? 256:0;
            Word(u.Obj()+0x154)=Layer(f);
            Word(u.Obj()+0x758)=f&16 ? P(this):0;
            Word(u.Obj()+0x19c)=bp[Ordinal(f)-32].Obj();
            world.Update(u,p);
            U& shape=Word(u.Entity()+0x1d4);
            Vector3 zero{};
            if (f&32) {
                struct { Vector3 center;float radius; } sphere{p,.875f};
                shape=Call(0x531110,{0,P(&sphere),P(&zero)},{P(shapes[j])});
            } else if (f&64) {
                auto box=AxisBox(p,{.5f,.75f,.5f},j);
                shape=Call(0x531320,{P(&box),0,0,0,P(shapes[j]),P(&zero)});
            } else shape=0;
        }
        world.Sync();
    }
    void Test(const Box& b) {
        Call(0x83dce0,{0,0,0,0,0,P(&hits)},{world.Obj(),0x100,P(&b)});
        Report();
    }
    void SphereQuery(Vector3 center,float radius,U flags) {
        struct { Vector3 center;float radius; } sphere{center,radius};
        Call(0x83de90,{0,0,0,0,P(&hits)},{world.Obj(),flags,P(&sphere)});
        Report();
    }
    void Report() {
        std::printf("[");
        for (auto& h:hits) Hits(h.type,(h.entity-8-P(units))/sizeof(units[0]),h.value);
        std::printf("]");
    }
    U Clear(Rect2i area,int j) {
        U except=!j ? 0:j==3 ? excluded.Obj():units[j].Obj();
        return Call(0x7044a0,{},{P(&sim),except,P(&area)})&255;
    }
    bool Find(Center& c,const Board& b,int j,U i) {
        U step=(i+j)%3,full=(i+j)&1,check=j&2,pad=j&1;
        if (pad) return Call(0x701f10,{target.Obj(),pad},{P(&sim),P(&c),step,full,check})&255;
        return Call(0x701930,{},{P(&sim),target.Obj(),P(&b.alternate),P(&c),step,full,check,pad})&255;
    }
    void Finish() { std::printf(" %u %u\n",queries,loaded); }
};
} // namespace sitetest
