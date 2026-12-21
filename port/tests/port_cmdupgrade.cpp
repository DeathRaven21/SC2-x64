#include "build_progress.h"
#include "cmdupgrade_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/CommandUpgrade.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/UnitMotion.h"

namespace cmdupgrade {
struct Navigator : IAiNavigator {
    void AbortMove(bool flag) override { Show(0x50+flag); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
};
struct Factory : CommandTaskFactory { using CommandTaskFactory::Upgrade; };
struct Driver : Native, SimSpawnService {
    Navigator nav;
    CUnitMotion motion{builder};
    CUnitGetBuiltTask parent;
    Factory factory;
    HeightMap heights{16,16};
    STIMap map{heights};
    gpg::BitArray2D ground{16,16},water{16,16};
    BuildOccupancy occupancy{map,ground,water};
    CUnitUpgradeTask* task=nullptr;
    Driver(const Sample& q):Native(q) {
        parent.mUnit=&builder;parent.mSim=&sim;
        sim.mSpawn=this;sim.mOccupancy=&occupancy;
        dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("ai_InstaBuild")).Get(sim)=n&4;
        actor.mConstant.mEntity.value=0x4321;
        builder.mUnitMotion=(n&1) ? &motion:nullptr;
        builder.mNavigator=(n%7) ? &nav:nullptr;
        maker.mPhysics.mMotionType=RULEUMT_Land;
        maker.mFootprint={2,2,0,0,0,0,0};
        builder.mVariable.mTransform28.position={5.f,2.f,3.f};
        builder.mLifecycle=std::make_shared<UnitLifecycle>();
        builder.mLifecycle->mFootprintMarked=true;
        actor.mLifecycle=std::make_shared<UnitLifecycle>();
        actor.mLifecycle->mFootprintMarked=true;
        builder.GetAttributes().mFireState=EFireState(n%3);
        actor.GetAttributes().mFireState=FIRESTATE_ReturnFire;
        builder.mUnitVariable.mUnknown2C[3]=1;
        builder.mUnitVariable.mUnknown74={0xf0000000u};
    }
    ~Driver() {
        builder.mUnitMotion=nullptr;
        builder.mNavigator=nullptr;
        sim.mDestroyed.clear();
    }
    Unit* ConstructUnit(const SUnitCreationData& c) override {
        Check(c.mBlueprint==&bp && c.mArmy==&army && c.mBuilder==&builder);
        Check(!c.mData.State() && !c.mFlag24 && c.mFlag25 && c.mMode==1);
        Check(c.mPose.position.x==5 && c.mPose.position.y==2 && c.mPose.position.z==3);
        Show(0x100+c.mFlag30);
        return n%19==4 ? nullptr:&actor;
    }
    void New() {
        task=static_cast<CUnitUpgradeTask*>(factory.Upgrade(parent,bp));
        Check(task->mBlueprint==&bp && task->mBuild.mMode=="Upgrade");
        Check(task->mUnit==&builder && task->mSim==&sim && task->mResultOut==&parent.mResult);
    }
    int Execute(U tick) {
        if (tick) builder.mVariable.mTransform44=builder.mVariable.mTransform28;
        builder.mUnitVariable.mFlags68[3]=(tick==1 && (n&2));
        builder.mUnitVariable.mFlags68[5]=(tick==2 && (n&8));
        actor.mVariable.mUnknown115=tick==2 && n%11==5;
        return task->Execute();
    }
    void Drop() { delete task;task=nullptr; }
    void Inspect() {
        if (task) {
            Show(task->mUnknown24);
            Show(task->mBuild.mTarget.Get()==&actor);
            Show(task->mReplacement.Get()==&actor);
        }
        Show(parent.mResult);Show(builder.mUnitVariable.mUnknown74.value);
        Show(U(builder.mUnitVariable.mUnknown20>>32));Show(U(actor.GetAttributes().mFireState));
        Show(actor.mVariable.mUnknown116);
        Show(builder.mLifecycle->mFootprintMarked);Show(actor.mLifecycle->mFootprintMarked);
        Show(occupancy.dirty);Show(actor.IsDestroyed());Show(sim.mDestroyed.size());
        State();
    }
};
} // namespace cmdupgrade
int main(int argc,char** argv) {
    return cmdupgrade::Cases<cmdupgrade::Driver>(argc,argv);
}
