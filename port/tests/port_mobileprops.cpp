#include "mobileprops_fixture.h"
#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "../src/moho/MobileBuildSite.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ProjectileBlueprint.h"
#include <windows.h>

namespace mobileprops {
using namespace Moho;
struct Rules : aibrain64::Catalog {
    EntityCategory reclaimable,immune;
    const EntityCategory& LookupCategory(const char* name) const override {
        if (!std::strcmp(name,"RECLAIMABLE")) return reclaimable;
        Check(!std::strcmp(name,"INVULNERABLE"));
        return immune;
    }
};
struct Driver {
    ScriptState vm;
    Rules rules;
    Sim sim;
    buildcheck::World world;
    RUnitBlueprint target{"site",&rules},type{"SitE",&rules},other{"other",&rules};
    RPropBlueprint data[4]{{"a",&rules},{"b",&rules},{"c",&rules},{"d",&rules}};
    Unit builder{&sim},units[4];
    Prop props[count];
    void Run(U n) {
        aibrain64::Run(vm,Script(n));
        sim.mLua=vm.Get();
        sim.mRules=&rules;
        sim.mOccupancy=&world.view;
        rules.reclaimable.mSet.Add(61);
        rules.immune.mSet.Add(62);
        target.mBlueprintOrdinal=13;
        target.mFootprint={4,4,15,0,0,-50,50};
        if (n%13) target.mEconomy.mRebuildBonusIds={"new","rebuild"};
        Check(builder.CScriptObject::Attach(aibrain64::Global(vm.Get(),"builder")));
        for (U j=0;j<4;++j) {
            data[j].mBlueprintOrdinal=61+j;
            auto& u=units[j];
            world.Add(u,(n+j)%4 ? type:other);
            u.mVariable.mUnknown115=(n+j)%7==0;
            u.mVariable.mUnknown114=(n+j)%3!=0;
            auto p=Position(n,j);
            p.y=site.y;
            if (j==2 && n%3) p.x+=.001f;
            world.Update(u,p);
        }
        for (U j=0;j<count;++j) {
            auto& p=props[j];
            p.mSim=&sim;
            Check(p.CScriptObject::Attach(aibrain64::Global(vm.Get(),("p"+std::to_string(j)).c_str())));
            p.mConstant.mBlueprint=data+Ordinal(n,j);
            p.mVariable.mUnknown64=Fraction(n,j);
            p.mVariable.mTransform28.position=Position(n,j);
            p.mSpatial=std::make_unique<EntitySpatialState>();
            p.mSpatial->entry=std::make_unique<SpatialEntry>(world.grid,0x200,&p);
            p.mSpatial->bounds=buildcheck::Bounds(p.mVariable.mTransform28.position);
            p.mSpatial->entry->Update(p.mSpatial->bounds);
            auto pos=p.mVariable.mTransform28.position;
            p.mSpatial->collision=std::make_unique<DColPrimSphere>(gpg::Sphere{pos,.875f},Vector3{});
        }
        lua_settop(vm.Get(),0);
        MobileBuildSite placement{builder,target,site};
        auto* match=placement.InProgress();
        std::printf("%d ",match ? int(match-units):-1);
        ScopedWeakPtr<Entity> retained;
        if (n%17==0) retained.Set(props);
        float bonus=-3;
        placement.RemoveWreckage(retained,bonus);
        placement.KillObstacles();
        props[0].Kill(n%2 ? &builder:nullptr,"direct",float(n%10));
        std::printf("%d %x ",retained.Get()?int(retained.Get()->AsProp()-props):-1,Bits(bonus));
        for (auto& p:props) std::printf("%d",p.mKilled*2+p.mUnknown1A1);
        std::printf(" %u %s\n",unsigned(sim.mDestroyed.size()),aibrain64::Result(vm).c_str());
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace mobileprops
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return mobileprops::Run<mobileprops::Driver>(argc>1?std::atoi(argv[1]):256);
}
