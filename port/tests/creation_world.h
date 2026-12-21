#pragma once
#include "creation_site.h"
#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CreationSite.h"
#include <windows.h>

namespace sitetest {
using namespace Moho;
struct Data : aibrain64::Catalog {
    EntityCategory upgrades;
    mutable U queries=0;
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"UPGRADEMODULE"));
        ++queries;
        return upgrades;
    }
};
struct Native : IAiTransport {
    Data rules;
    Sim sim;
    buildcheck::World world;
    RUnitBlueprint target{"main",&rules};
    RUnitBlueprint bp[2]{{"other",&rules},{"upgrade",&rules}};
    Unit units[nUnits],excluded;
    CUnitMotion motion{units[0]};
    gpg::fastvector_n<SpatialHit,2> hits;
    mutable U loaded=0;
    bool IsTeleporter() const override { return false; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(Vector3) override { std::abort(); }
    bool Contains(Unit* u) const override {
        ++loaded;
        return Loaded(U(u-units));
    }
    Native() {
        sim.mRules=&rules;
        rules.upgrades.mHelper.mRules=&rules;
        rules.upgrades.mSet.Add(33);
        for (U j=0;j<2;++j) {
            bp[j].mFootprint={2,2,15,0,0,-50,50};
            bp[j].mBlueprintOrdinal=int(32+j);
        }
        for (U j=0;j<nUnits;++j) {
            units[j].mSim=&sim;
            world.Add(units[j],bp[0]);
        }
        excluded.mTransport=this;
    }
    void Start(U i,const Board& b) {
        rules.queries=loaded=0;
        world.Begin(sim,target,b);
        for (U j=0;j<nUnits;++j) {
            U f=Flags(i,j);
            auto p=Position(i,j);
            auto& u=units[j];
            u.mVariable.mUnknown115=(f&3)==3;
            u.mVariable.mLayer=ELayer(Layer(f));
            u.mUnitMotion=f&16 ? &motion:nullptr;
            u.mConstant.mBlueprint=bp+Ordinal(f)-32;
            world.Update(u,p);
            auto& shape=u.mSpatial->collision;
            if (f&32) shape=std::make_unique<DColPrimSphere>(gpg::Sphere{p,.875f},Vector3{});
            else if (f&64) {
                auto box=AxisBox(p,{.5f,.75f,.5f},j);
                draw::Box3f value{};
                static_assert(sizeof value==sizeof box);
                std::memcpy(&value,&box,sizeof value);
                shape=std::make_unique<DColPrimBox>(value,Vector3{});
            } else shape.reset();
        }
    }
    void Test(const Box& b) {
        draw::Box3f box{};
        std::memcpy(&box,&b,sizeof box);
        world.view.QueryOrientedBox(box,0x100,hits);
        Report();
    }
    void SphereQuery(Vector3 center,float radius,U flags) {
        world.view.QuerySphere({center,radius},flags,hits);
        Report();
    }
    void Report() {
        std::printf("[");
        for (auto& h:hits) Hits(h.type,U(static_cast<Unit*>(h.entity)-units),h.value);
        std::printf("]");
    }
    U Clear(Rect2i area,int j) {
        Unit* except=!j ? nullptr:j==3 ? &excluded:units+j;
        return IsCreationSiteClear(sim,except,area);
    }
    bool Find(Center& c,const Board& b,int j,U i) {
        SCoordsVec2 p{c.x,c.z};
        int step=int((i+j)%3);
        auto* args=b.noMass ? &world.args:nullptr;
        bool ok=j&1 ? FindCreationSite(sim,target,p,step,(i+j)&1,j&2,j&1,args)
                    : FindCreationSite(sim,target,world.terrain.alternate,p,step,(i+j)&1,j&2,j&1,args);
        c={p.x,p.z};
        return ok;
    }
    void Finish() { std::printf(" %u %u\n",rules.queries,loaded); }
};
} // namespace sitetest
