#include "build_actor.h"
#include "cmdrepair_fixture.h"
#include "../src/moho/CommandRepair.h"

namespace cmdrepair {
struct Factory : CommandTaskFactory { using CommandTaskFactory::Repair; };
struct Driver : NativeBuild {
    Factory factory;
    CUnitRepairTask* task=nullptr;
    explicit Driver(const Sample& q):NativeBuild(q) {
        builder.GetAttributes().mValues[18]=Range(n);
        builder.mUnitVariable.mUnknown20|=Assistance(n);
        maker.mEconomy.mNeedToFaceTargetToBuild=(n&2) && n%7==4;
        actor.mVariable.mTransform28.position={X(n),-1,18};
        actor.GetAttributes().mUnknownB6=n%19!=6;
        actor.mUnitVariable.mUnknown2C[0]=float(n%3)*.5f;
        actor.mUnitVariable.mUnknown20|=StateFlags(n);
        if (n%5==1) actor.mUnitVariable.mUnknown20|=1ll<<UNITSTATE_HasEngineerBuilding;
        bp.mPhysics.mFuelUseTime=n%5?0:12;
        bp.mAir.mCanFly=n&1;
        bp.mPhysics.mSkirtSizeX=2;bp.mPhysics.mSkirtSizeZ=3;
        if (n%15==4) actor.mVariable.mLayer=LAYER_Air;
        if (n%3==0) actor.mNavigationAgent=&other;
        other.mUnknown28=int(n%7)-1;
        if (n&1) actor.mBuildTarget.Set(&builder);
        builder.mVariable.mUnknown1C[0]=7;builder.mVariable.mUnknown1C[1]=10;
    }
    void New() {
        task=static_cast<CUnitRepairTask*>(factory.Repair(parent,actor));
        Check(task->mTarget.Get()==&actor && task->mCommand==&command && task->Subscribed());
        Check(task->mRepair.mUnit==&builder && task->mResultOut==&parent.mResult);
        Check(thread->mTaskTop==task);
    }
    void Retarget(U flag) {
        thread->StartWaiting();thread->mPending=4;
        command.mTarget.mEntity.Set(flag==0?nullptr:(flag==1?&builder:&actor));
        command.Notify(ECommandEvent(flag));
        Show(0x900+flag);
    }
    int Execute(U tick) {
        arm.SetArmReady(tick!=2 || n%4!=0);
        builder.mUnitVariable.mFlags68[3]=tick==2 && n%4==1;
        builder.mUnitVariable.mFlags68[5]=tick==3 && n%5==2;
        if (tick==4 && n%8==3) builder.mGuards.mMembers.resize(1,&builder);
        int result=task->Execute();
        MoveChild(task);
        return result;
    }
    void Drop() { delete task;task=nullptr;Check(command.First()==nullptr); }
    void Inspect() {
        if (task) {
            Show(task->mUnknown24);Show(task->FullyRestored());Show(task->mTarget.Get()==&actor);
            Show(task->mActive.Get()==&actor);Show(task->mFocus.Get()==&builder);
            Show(task->mGuardCount);Show(task->mStationary);Show(task->mAssisting);
            Show(Bits(task->mRepair.mIncrement));Show(task->mRepair.mActive);
        }
        Show(parent.mResult);
        ChildState();
    }
};
} // namespace cmdrepair
int main(int argc,char** argv) {
    return cmdrepair::Cases<cmdrepair::Driver>(argc,argv);
}
