#include "build_actor.h"
#include "cmdcapture_fixture.h"
#include "../src/moho/CommandCapture.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitLifecycle.h"

namespace capture {
struct Factory : CommandTaskFactory { using CommandTaskFactory::Sacrifice; };
struct Driver : NativeBuild {
    Army otherArmy;
    ReconBlip blip{&sim};
    CUnitSacrificeCaptureTask* task=nullptr;
    explicit Driver(const Trial& q) : NativeBuild(q) {
        Check(!vm.Run(callbacks,"@cmdsacrifice"));
        lua_getglobal(L,"blip");Check(blip.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        otherArmy.mConstant.mIndex=1;
        army.SetUnitCap(q.Cap());army.SetIgnoreUnitCap(q.Ignore());
        actor.mArmy=q.Ownerless()?nullptr:q.Allied()?&army:&otherArmy;
        actor.mVariable.mLayer=q.Air()?LAYER_Air:LAYER_Land;
        actor.mVariable.mTransform28.position={q.X(),-1,16};
        actor.GetAttributes().mUnknownB5=q.Capturable();
        if (q.Mobile()) actor.mUnitMotion=&motion;
        actor.mCaptureRate=q.OtherRate();
        if (q.Busy()) actor.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_BeingCaptured;
        maker.mEconomy.mCaptureRate=q.Rate();
        bp.mEconomy.mCaptureTimeMult=3;
        bp.mEconomy.mSacrificeCaptureTimeMult=q.Multiplier();
        bp.mGeneral.mCapCost=q.Cost();
        bp.mFootprint.mSizeX=q.Width();bp.mFootprint.mSizeZ=q.Depth();
        builder.GetAttributes().mValues[19]=q.Range();
        blip.mArmy=actor.mArmy;blip.mConstant.mBlueprint=&bp;
        blip.mVariable.mTransform28=actor.mVariable.mTransform28;
        blip.mVariable.mLayer=actor.mVariable.mLayer;
        blip.mSource.Set(n%19==6?nullptr:&actor);
        blip.mPerArmy.resize(1);blip.mPerArmy[0].mFlags=q.Visible()?4:16;
        if (q.Linked()) actor.EnsureLifecycle().mReconBlips.resize(1,&blip);
        command.mVariable.mType=UNITCOMMAND_Sacrifice;
        command.mTarget.mType=STITARGET_Entity;
        command.mTarget.mEntity.Set(q.Missing()?nullptr:q.UseBlip()?static_cast<Entity*>(&blip):&actor);
    }
    ~Driver() {
        command.mTarget={};
        actor.mUnitMotion=nullptr;
        if (actor.mLifecycle) actor.mLifecycle->mReconBlips.ResetStorage();
    }
    bool New(const Trial& q) {
        if (!n) {
            CUnitSacrificeCaptureTask blank;
            Check(!blank.mCommand && !blank.mTarget.Get() && !blank.mActive && !blank.mProgress);
            Show(blank.mRequired);Show(Bits(blank.mRange));
        }
        task=dynamic_cast<CUnitSacrificeCaptureTask*>(Factory{}.Sacrifice(parent,command.mTarget));
        Show(parent.mResult);Check(bool(task)!=q.Missing());
        if (!task) return false;
        Check(task->mCommand==&command && task->Subscribed() && thread->mTaskTop==task);
        return true;
    }
    void Retarget(U event) {
        thread->StartWaiting();thread->mPending=17;
        command.mTarget.mEntity.Set(event?static_cast<Entity*>(&actor):&blip);
        command.Notify(ECommandEvent(event));Show(0x991+event);
    }
    int Execute(const Trial& q,U tick) {
        actor.mVariable.mTransform28.position.x=blip.mVariable.mTransform28.position.x=
            q.Leave() && tick>3 ? 30.f:q.X(tick);
        if (n%23==2 && tick==4) actor.mVariable.mUnknown115=true;
        if (n%31==14 && tick==3) task->mTarget.Set(nullptr);
        if (n%29==13 && tick==5) actor.GetAttributes().mUnknownB5=false;
        if (n%17==7 && tick==5) army.SetUnitCap(0);
        arm.SetArmReady(tick!=2 || n%3==0);
        int result=task->Execute();
        MoveChild(task);
        return result;
    }
    void Drop() { delete task;task=nullptr;Check(command.First()==nullptr); }
    void Inspect() {
        if (task) {
            Show(0xa00+task->mUnknown24);Show(task->mActive);
            Show(task->mProgress);Show(task->mRequired);Show(Bits(task->mRange));
            auto* e=task->mTarget.Get();
            Show(!e?0:e==&actor?1:2);
        }
        Show(parent.mResult);Show(builder.IsDestroyed());Show(U(sim.mDestroyed.size()));
        if (!sim.mDestroyed.empty()) Check(sim.mDestroyed.front()==&builder);
        Show(Bits(actor.mCaptureRate));
        Show(builder.mAttackTarget.Get()==&blip);
        ChildState();
    }
};
} // namespace capture
int main(int argc,char** argv) { return capture::Cases<capture::Driver>(argc,argv); }
