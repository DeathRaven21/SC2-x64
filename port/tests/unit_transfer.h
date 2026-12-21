#pragma once
#include "build_actor.h"
#include "unittransfer_fixture.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/UnitTransfer.h"

namespace transfer {
struct Destination : Army {
    CAiBrain brain;
    CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
};
struct Driver : NativeBuild,SimSpawnService {
    Destination target;
    explicit Driver(const Trial& q) : NativeBuild(q) {
        Check(!vm.Run(callbacks,"@unittransfer"));
        lua_getglobal(L,"receiver");
        Check(target.brain.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mSpawn=this;
        target.mConstant.mIndex=1;
        target.SetUnitCap(q.Cap());target.SetIgnoreUnitCap(q.Ignore());
        target.economy.mSim=&sim;
        maker.mGeneral.mCapCost=q.Cost();
        maker.mEconomy.mMassValue=q.Mass();maker.mEconomy.mEnergyValue=q.Energy();
        if (n%4!=2) maker.mGeneral.mExperienceTable="table";
        builder.mVariable.mUnknown115=q.Dead();builder.mUnknown1A1=q.Destroyed();
        builder.mVariable.mUnknown1C[0]=q.HP();
        builder.mVariable.mLayer=ELayer(q.Layer());
        builder.mUnitVariable.mUnknown18=q.Experience();
        builder.mUnitVariable.mUnknown78[0]=q.Name();
        actor.mVariable.mUnknown115=false;
        actor.mVariable.mUnknown1C[0]=80;actor.mVariable.mUnknown1C[1]=100;
        actor.mUnitVariable.mUnknown78[0]="fresh";
        actor.mUnitVariable.mUnknown18=9;
        actor.mUnitVariable.mFlags68[6]=n%7==3;
    }
    Unit* ConstructUnit(const SUnitCreationData& d) override {
        Check(d.mArmy==&target && d.mBlueprint==&maker && !d.mBuilder && !d.mData.State());
        Show(d.mFlag24);Show(d.mFlag25);Show(d.mMode);Show(d.mFlag30);
        auto p=d.mPose.position;
        Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        actor.mArmy=d.mArmy;actor.mConstant.mBlueprint=d.mBlueprint;
        actor.mVariable.mTransform28=d.mPose;
        return &actor;
    }
    void Transfer(const Trial& q) {
        auto* u=ChangeUnitArmy(sim,q.Null()?nullptr:&builder,target);
        Check(u==(q.Succeeds()?&actor:nullptr));
        Show(!!u);Show(builder.IsDestroyed());
        Show(U(sim.mDestroyed.size()));Show(!sim.mDestroyed.empty() && sim.mDestroyed.front()==&builder);
        Show(Bits(actor.mVariable.mUnknown1C[0]));
        Show(actor.mUnitVariable.mUnknown18);
        auto& name=actor.mUnitVariable.mUnknown78[0];
        std::printf("[%s]",name.c_str());
        for (auto* team:{&army,static_cast<Army*>(&target)})
            for (auto* key:names) {
                auto* item=team->stats.Find(key);
                Show(item?U(item->mValue.load()):0);
            }
    }
};
} // namespace transfer
