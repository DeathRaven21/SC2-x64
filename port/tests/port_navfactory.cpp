#include "navcontrol.h"
#include "navfactory_fixture.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace navfactory {
struct Host : Army {
    CAiBrain brain;
    CTaskStage stage;
    Host() { brain.mTaskStages[0]=&stage; }
    CAiBrain* GetBrain() const override { Log(0xc2);return const_cast<CAiBrain*>(&brain); }
};
struct Probe : CAiNavigatorImpl {
    void SetSpeedThroughGoal(bool) override { std::abort(); }
};
struct Driver : Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Host army;
    std::unique_ptr<IAiNavigator> owned;
    CAiNavigatorImpl* impl=nullptr;
    int tasks=TaskInstanceCount(),navigators=CAiNavigatorImpl::InstanceCount();
    int scripts=CScriptObject::InstanceCount(),threads=TaskThreadInstanceCount();
    Driver(NativeEngine& e,const Case& d):Native(e,d) {
        CScriptObject::Register(L);
        Check(!vm.Run(d.Module(),"@fixture"));
        unit.mArmy=&army;e.sim.mLua=L;
        unit.mUnitVariable.mMovement=RULEUMT_Jump;
        unit.mUnitVariable.mPathMove=PMT_Air;
        a.mBucketId=0;a.mMotionFlags=3;
    }
    void Count() {
        Log(TaskInstanceCount()-tasks);Log(CAiNavigatorImpl::InstanceCount()-navigators);
        Log(CScriptObject::InstanceCount()-scripts);Log(TaskThreadInstanceCount()-threads);
        Log(army.stage.mRunning.Empty());Log(army.stage.mWaiting.Empty());
    }
    void Blank(const Case& d) {
        gpg::DListNode a,b;
        b.MoveToTailOf(&a);
        b.Unlink();
        Check(a.Empty() && b.Empty());
        Probe* base=new Probe;
        Count();
        if (d.destroy==0) delete base;
        else if (d.destroy==1) delete static_cast<CTask*>(base);
        else delete static_cast<CScriptObject*>(base);
        if (d.blank) {
            CAiNavigatorAir empty;
            Check(!empty.mUnit && !empty.mThread && !empty.mTracked.Get());Count();
        } else {
            CAiNavigatorLand empty;
            Check(!empty.mUnit && !empty.mThread && !empty.mTracked.Get());Count();
        }
    }
    void Make(const Case& d) {
        owned=d.air ? CreateAiNavigatorAir(unit):CreateAiNavigatorLand(unit);
        unit.mNavigator=owned.get();
        impl=dynamic_cast<CAiNavigatorImpl*>(owned.get());
        Check(impl && impl->GetUnit()==&unit);
        impl->Reserved64();Log(impl->Reserved68());
        impl->PushTable(L);
        lua_setglobal(L,"current");
        Status();
    }
    void Status() {
        lua_getglobal(L,"status");
        Check(!lua_pcall(L,0,1,0));
        std::printf("%s ",lua_tostring(L,-1));lua_pop(L,1);
    }
    void Move(const Case& d) { Log(impl->SetGoalXYZ(d.point,true)); }
    void Show() {
        Log(impl->GetStatus());Log(impl->mThread!=nullptr);Log(impl->mOwned);
        Log(a.mMotionFlags);Log(a.mUnknown28);Log(lua_gettop(L));
        Raw(&impl->mGoal,3);
        auto cell=impl->GetSyncCell();Raw(&cell,1);
    }
    void Tick() { army.stage.Tick(); }
    void Stop() { army.stage.DestroyThreads(); }
    void Wait() { impl->mThread->StartWaiting(); }
    void Drop(const Case& d) {
        unit.mNavigator=nullptr;
        if (d.destroy==0) owned.reset();
        else {
            owned.release();
            if (d.destroy==1) delete static_cast<CTask*>(impl);
            else delete static_cast<CScriptObject*>(impl);
        }
        impl=nullptr;
    }
};
} // namespace navfactory
int main(int argc,char** argv) { return navfactory::Run<navcontrol::NativeEngine,navfactory::Driver>(argc,argv); }
