#include "build_actor.h"
#include "gpg/Archive.h"
#include "cmdreclaim_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/CommandReclaim.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ReconBlip.h"

namespace reclaim {
struct Factory : CommandTaskFactory { using CommandTaskFactory::Reclaim; };
struct Recon : CAiReconDBImpl {
    bool visible=false;
    unsigned Visibility(gpg::Vector3 p,unsigned flags) const override {
        Check(flags==8);Show(Bits(p.x));return visible?flags:0;
    }
};
struct World : NativeBuild {
    Recon recon;
    ReconBlip blip{&sim};
    Prop wreck{&sim};
    Unit& salvage=guards[0];
    CUnitReclaimTask* task=nullptr;
    explicit World(const Trial& q):NativeBuild(q) {
        Check(!vm.Run(reclaim::script,"@cmdreclaim") && !vm.Run(q.Replacement(),"@wreck"));
        lua_getglobal(L,"wreck");Check(wreck.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        lua_getglobal(L,"blip");Check(blip.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        Attach(salvage,"salvage");
        recon.visible=bool(n&1);army.mRecon=&recon;
        if (q.Close()) { maker.mAir.mCanFly=true;builder.mNavigationAgent=nullptr; }
        maker.mEconomy.mMaxBuildDistance=q.Range();
        maker.mEconomy.mReclaimRate=q.Rate();maker.mAI.mGuardScanRadius=14;
        bp.mFootprint.mSizeX=q.Width();bp.mFootprint.mSizeZ=q.Depth();
        if (q.Patrol()) builder.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Patrolling;
        if (q.Guard()) builder.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Guarding;
        if (q.Assist()) builder.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_AssistingCommander;
        builder.mVariable.mUnknown115=false;
        actor.mVariable.mUnknown115=false;
        actor.mVariable.mUnknown1C[0]=q.HP();
        actor.mUnknown1A1=q.Destroyed();
        actor.GetAttributes().mUnknownB4=q.Allow();
        builder.GetAttributes().mUnknownB4=true;
        actor.GetAttributes().mValues[24]=q.Regen();
        if (q.NoReclaim()) actor.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_NoReclaim;
        wreck.mReclaimTime=q.ReclaimTime();wreck.mReclaimEnergy=q.Energy();wreck.mReclaimMass=q.Mass();
        salvage.mUnitConstant.mValues={q.ReclaimTime(),q.Mass(),q.Energy()};
        salvage.mArmy=&army;salvage.GetAttributes().mUnknownB4=true;
        for (Entity* e:{static_cast<Entity*>(&actor),static_cast<Entity*>(&wreck),
                        static_cast<Entity*>(&salvage),static_cast<Entity*>(&blip)}) {
            e->mConstant.mBlueprint=&bp;
            e->mVariable.mLayer=q.Air()?LAYER_Air:LAYER_Land;
            e->mVariable.mTransform28={{1,0,0,0},{q.X(),2,16}};
            if (e!=&actor) {
                e->mVariable.mUnknown1C[0]=float(5+n%17);e->mVariable.mUnknown1C[1]=20;
                e->mVariable.mUnknown64=n%3==0?.75f:1.f;
            }
        }
        blip.mSource.Set(q.LostSource()?nullptr:&actor);
        command.mVariable.mType=UNITCOMMAND_Reclaim;
        command.mTarget.mType=STITARGET_Entity;
        Entity* dst=&actor;
        if (q.UseProp()) dst=&wreck;
        if (q.Contact()) dst=&blip;
        if (q.Self()) dst=&builder;
        command.mTarget.mEntity.Set(q.Absent()?nullptr:dst);
    }
    ~World() { command.mTarget={};army.mRecon=nullptr; }
    bool New(const Trial& q) {
        if (!n) {
            CUnitReclaimTask shell;
            Check(!shell.mCommand && !shell.mTarget.Get() && !shell.mActive &&
                  !shell.mRequest && !shell.mPositionOnly);
        }
        task=dynamic_cast<CUnitReclaimTask*>(Factory{}.Reclaim(parent,command.mTarget));
        Show(parent.mResult);Check(bool(task)!=q.Absent());
        if (!task) return false;
        Check(task->mCommand==&command && task->Subscribed() && thread->mTaskTop==task);
        Check(army.economy.mRequests.mNext==task->mRequest.get());
        for (float a:{task->mPosition.x,task->mPosition.y,task->mPosition.z}) Show(Bits(a));
        return true;
    }
    void Retarget(const Trial& q) {
        thread->StartWaiting();thread->mPending=23;
        auto& target=command.mTarget;
        target.mType=q.PositionOnly()?STITARGET_Position:STITARGET_Entity;
        target.mPosition={22,2,16};
        target.mEntity.Set(q.PositionOnly()?nullptr:static_cast<Entity*>(&wreck));
        command.Notify(ECommandEvent(n%3));Show(0x990+n%3);
    }
    int Execute(const Trial& q,U tick) {
        arm.SetArmReady(q.Ready(tick));
        if (auto* e=task->mTarget.Get()) e->mVariable.mTransform28.position.x=q.X(tick);
        if (tick==4 && n%31==7) task->mTarget.Set(nullptr);
        auto& request=*task->mRequest;
        request.mRequested.mEnergy=1;request.mAvailable.mEnergy=q.Available(tick);
        int result=task->Execute();
        MoveChild(task);
        return result;
    }
    void Drop() {
        delete task;task=nullptr;
        Check(command.First()==nullptr && army.economy.mRequests.Empty());
    }
    void State() {
        if (task) {
            Show(0xa00+task->mUnknown24);Show(task->mActive);Show(task->mPositionOnly);
            auto* e=task->mTarget.Get();
            Show(!e?0:e==&actor?1:e==&wreck?2:e==&blip?3:e==&salvage?4:5);
            Show(Bits(task->mIncrement));
            for (int i=0;i<3;++i) Show(Bits(task->mYield[i]));
        }
        Show(parent.mResult);Show(thread->mWaiting);Show(thread->mPending);
        Show(wreck.mKilled);Show(Bits(wreck.mVariable.mUnknown64));
        Show(Bits(salvage.mVariable.mUnknown64));Show(Bits(salvage.mVariable.mUnknown1C[0]));
        Show(U(sim.mDestroyed.size()));
        Show(builder.mBuildTarget.Get()==&wreck);Show(builder.mBuildTarget.Get()==&salvage);
        for (int i=0;i<3;++i) {
            Show(Bits(army.economy.mGiven[i]));Show(Bits(army.economy.mTotals.mValues[2][i]));
        }
        NativeBuild::State();
    }
};
} // namespace reclaim

int main(int argc,char** argv) {
    Moho::Unit::RegisterReflection();
    Moho::Prop::RegisterReflection();
    gpg::SER_RunHelpers();
    return reclaim::Run<reclaim::World>(argc,argv);
}
