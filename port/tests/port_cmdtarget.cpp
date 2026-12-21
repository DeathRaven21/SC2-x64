#include "../src/moho/CUnitCommand.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitBlueprint.h"
#include "cmdtarget_fixture.h"

namespace cmdtarget {
using namespace Moho;
using namespace gpg;
struct Rules : RRuleGameRules {
    EntityCategory mobile,upgrade;
    mutable U calls=0;
    int next=0;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        ++calls;
        if (!std::strcmp(name,"MOBILE")) return mobile;
        Check(!std::strcmp(name,"UPGRADEMODULE"));
        return upgrade;
    }
};

struct Native {
    Rules rules;
    Sim sim;
    EntityDB db;
    RUnitBlueprint bp{"orders",&rules};
    CRandomStream rng;
    Unit unit{&sim};
    Entity plain{&sim};
    ReconBlip blip{&sim};
    Entity* objects[3]{&plain,&unit,&blip};
    static void Setup() {}
    explicit Native(const Data& d) : rng(d.seed) {
        sim.mRules=&rules;
        sim.mRandom=&rng;
        sim.mEntities=&db;
        bp.mBlueprintOrdinal=d.ordinal;
        bp.mSizeY=d.sizeY;
        bp.mCollisionOffsetX=d.offset.x;
        bp.mCollisionOffsetY=d.offset.y;
        bp.mCollisionOffsetZ=d.offset.z;
        bp.mFootprint.mSizeX=2; bp.mFootprint.mSizeZ=5;
        bp.mAltFootprint.mSizeX=3; bp.mAltFootprint.mSizeZ=7;
        for (U j=0;j<d.count;++j) bp.mAI.mTargetBones.emplace_back(Name(j));
        for (U j=32;j<128;++j) {
            if ((d.flags>>(j%32))&1) rules.mobile.mSet.Add(j);
            if ((d.seed>>(j%32))&1) rules.upgrade.mSet.Add(j);
        }
        for (U i=0;i<3;++i) {
            auto& e=*objects[i];
            e.mConstant.mEntity={ids[i]};
            e.mConstant.mBlueprint=&bp;
            std::memcpy(&e.mVariable.mTransform28,&d.current,28);
            std::memcpy(&e.mPendingCoords,&d.pending,28);
            e.mVariable.mUnknown115=(d.flags>>i)&1;
            e.mVariable.mUnknown117=(d.flags>>(i+4))&1;
            e.mVariable.mLayer=d.flags&(1u<<(i+8)) ? LAYER_Air:LAYER_Land;
            Check(db.Index(e) && !db.Index(e));
        }
        if (d.flags&256) blip.mSource.Set(&unit);
        std::memcpy(&blip.mOffset,&d.blip,12);
    }
    void CheckOrders() {
        CUnitCommand cmd;
        cmd.mSim=&sim;
        cmd.mConstant.mBlueprint=&bp;
        for (auto type:{UNITCOMMAND_BuildFactory,UNITCOMMAND_BuildMobile,UNITCOMMAND_Attack}) {
            cmd.mVariable.mType=type;
            Show(cmd.IsNonModuleFactoryBuild());
        }
    }
    void Trace(SCommandTarget& t) {
        Show(t.mType); Show(t.mBone); Show(t.mMobile);
        Show(t.IsValid()); Show(t.IsMobile()); Show(t.LostOrDead()); Show(t.IsAir());
        auto* resolved=t.Resolve();
        Show(resolved ? resolved->mConstant.mEntity.value : 0);
        floats::Print(t.mPosition);
        floats::Print(t.Snapshot());
        floats::Print(t.Position(false));
        floats::Print(t.Position(true));
        floats::Print(t.Cell());
        floats::Print(t.Bounds());
    }
    void Targets(const Data& d) {
        SCommandTarget empty,none(static_cast<Entity*>(nullptr));
        Trace(empty); Trace(none);
        Vector3 p{d.input.pos.x,d.input.pos.y,d.input.pos.z};
        SCommandTarget point(p);
        Trace(point);
        SSTITarget snapshot;
        std::memcpy(&snapshot,&d.input,sizeof snapshot);
        SCommandTarget from(snapshot,sim),copy;
        Trace(from);
        for (auto* e:objects) {
            SCommandTarget t(e);
            Trace(t);
            copy=t;
            Trace(copy);
            Show(from.SameEntity(t)); Show(copy.SameEntity(t));
            auto& same=copy;
            copy=same;
            copy.SelectTargetBone();
            Show(copy.mBone);
            copy=none;
        }
        db.Unindex(plain);
        Check(!db.Find(plain.mConstant.mEntity));
        // A destroyed target leaves its type and last position intact.
        auto expired=std::make_unique<Entity>(&sim);
        expired->mVariable.mTransform28=plain.mVariable.mTransform28;
        SCommandTarget stale(expired.get());
        expired.reset();
        Trace(stale);
    }
    void Finish() { Show(rules.calls); Show(rng.mTwister.Next()); }
};
} // namespace cmdtarget
int main(int argc,char** argv) {
    return cmdtarget::Cases<cmdtarget::Native>(argc>1 ? std::atoi(argv[1]):256);
}
