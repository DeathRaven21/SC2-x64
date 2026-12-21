#pragma once
#include "build_occupancy.h"
#include "spatial_entities.h"
#include "unit_runtime.h"
#include "../buildcheck_fixture.h"

namespace buildcheck {
using namespace placement;
struct Blueprint {
    U vt[6]{0,0,0,0,0x5a7620};
    U data[0x938/4]{P(vt)};
    U Obj() const { return P(data); }
};
struct World {
    struct Cost {
        std::uint16_t width=dim,height=dim;
        U pad=0;
        Pos origin{};
        const B* data=nullptr;
    };
    occupancy::Spatial terrain;
    spatial32::Space grid{dim,dim};
    std::array<U,0x50178/4> storage{};
    U resources[5]{};
    Cost land,water;
    U pointers[6]{0,P(&land),0,0,P(&water)};
    U holders[6]{0,P(pointers+1),0,0,P(pointers+4)};
    U path[5]{0,0,0,P(holders),P(holders+6)},owner=P(path);
    U Obj() const { return P(storage.data()); }
    World() {
        std::memcpy(storage.data(),terrain.storage.data(),sizeof(terrain.storage));
        Call(0x5e88c0,{},{P(resources)});
        Rect2i mass{5,5,7,7},hydro{9,8,11,10};
        Call(0x5e89d0,{0,P(resources)},{1,P(&mass)});
        Call(0x5e89d0,{0,P(resources)},{2,P(&hydro)});
    }
    ~World() {
        bvser32::Word(0x18ca52c)=0;
        Call(0x5e8900,{0,P(resources)});
    }
    void Begin(U* sim,Blueprint& bp,const Board& b) {
        storage[0]=P(sim);
        sim[0x8d0/4]=P(terrain.map);
        sim[0x8d4/4]=P(resources);
        sim[0x928/4]=Obj();
        sim[0x92c/4]=P(&owner);
        bvser32::Word(0x18ca52c)=P(sim);
        *reinterpret_cast<B*>(0x18ca50d)=b.waterChecks;
        land.origin=water.origin=b.origin;
        land.data=b.costs[0];
        water.data=b.costs[1];
        terrain.Begin(b);
        terrain.Clear();
        storage[0x50174/4]=0;
        terrain.Fill(b.mask,b.area,b.fill);
        std::memcpy(bp.data+0xdc/4,&b.primary,16);
        bp.data[0x75c/4]=Bits(b.variation);
        std::memcpy(bp.data+0x784/4,b.skirt,16);
        bp.data[0x7ac/4]=b.layers;
        bp.data[0x7b0/4]=b.restriction;
        bp.data[0x7b4/4]=b.mobile;
        static const char* args[]{"fixture","/NoMaSs"};
        bvser32::Word(0x16875a0)=b.noMass ? 2:1;
        bvser32::Word(0x16875a4)=P(args);
    }
    void Sync() { std::memcpy(storage.data()+1,grid.grid,sizeof(grid.grid)); }
    void Add(unit32::Unit& u,Blueprint& bp,U flags=0x100) {
        bvser32::Word(u.Obj()+0x19c)=bp.Obj();
        grid.Add(u.Entity(),flags);
    }
    void Update(unit32::Unit& u,Vector3 p) {
        auto bounds=Bounds(p);
        std::memcpy(reinterpret_cast<void*>(u.Entity()+0x24c),&bounds,sizeof bounds);
        grid.Update(u.Entity(),&p,&bounds);
    }
};
inline void Prepare() {
    spatial32::Prepare();
    Call(0x10671e0);
    bvser32::Word(0x193d3cc)=1;
}
} // namespace buildcheck
