#include "../src/moho/Unit.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
#include "addweapon_fixture.h"
extern "C" {
#include <lua.h>
}

namespace addweapon {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Army : SimArmy {
    CAiBrain brain;
    CTaskStage stage;
    Army() { brain.mTaskStages[2]=&stage; }
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Army army;
    Sim sim;
    Unit unit{&sim};
    Entity victim{&sim};
    CUnitCommandQueue queue{&unit};
    RUnitBlueprint body{"body",&rules};
    std::unique_ptr<RWeaponBlueprint> data[10];
    CAiAttackerImpl* a=nullptr;
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        Check(!vm.Run(setup,"@addweapon"));
        lua_getglobal(L,"unit");Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        unit.mConstant.mBlueprint=&body;unit.mArmy=&army;
        unit.mConstant.mEntity.value=3;unit.mVariable.mLayer=LAYER_Land;unit.mCommandQueue=&queue;
        victim.mConstant.mEntity.value=9;victim.mConstant.mBlueprint=&body;
        victim.mVariable.mLayer=LAYER_Land;victim.mVariable.mTransform28.position.x=2;
        for (auto& p:data) {
            p=std::make_unique<RWeaponBlueprint>("slot",&rules);
            p->mFireTargetLayerCaps.mLayers[LAYER_Land]=LAYER_Land;
            p->mHeadingArcRange=180;p->mMaxRadius=8;p->mMaxHeightDiff=50;
        }
    }
    template<class T> static void TestVector() {
        std::vector<T*> list;
        T first,second,third;
        list.reserve(2);
        list.insert(list.end(),2,&first);list.reserve(12);
        list.insert(list.begin(),&second);list.insert(list.end()-1,4,&third);
        list.erase(list.begin()+1,list.begin()+3);
        Check(list.size()==5);
        for (auto* item:list) Print(item==&first?4u:item==&second?7u:9u);
    }
    static void Vectors() { TestVector<UnitWeapon>();TestVector<CAcquireTargetTask>(); }
    void Trace(U i) {
        auto* w=a->WeaponAt(i);auto& task=a->mTargetTasks[i];
        Check(task->mWeapon==w && task->mAttacker==a && task->mUnit==&unit);
        auto* ft=w->mTask->mThread;auto* at=task->mThread;
        Check(ft->mStage==&a->mStage && at->mStage==&a->mStage);
        Print(U(ft->mWaiting)+2*U(at->mWaiting)+4*U(w->mEnabled)+8*U(w->mTarget.mType));
        Print(U(ft->mPending));Print(U(at->mPending));Print(U(w->mTask->TicksRemaining()));Print(w->mAimCounter);
    }
    void Add(U i,const Sample& s) {
        auto& bp=*data[i];unit.mUnknown9B2=false;
        bp.mInitiallyDisabled=(s.wait>>i)&1;bp.mManualFire=(s.manual>>i)&1;bp.mIsMelee=i==s.count;
        bp.mRateOfFire=s.rate;bp.mTargetCheckInterval=s.seconds;bp.mLabel=char('a'+i);
        auto* w=unit.mAttacker->AddWeapon(bp);
        Check(w->mIndex==int(i) && w==a->WeaponAt(i) && w->mBlueprint==&bp);
        Check(unit.mUnknown9B2 && CAcquireTargetTask::InstanceCount()==int(i+1));
        Check(a->WeaponCount()==i+1 && a->mTargetTasks.size()==i+1);
        Trace(i);Print(U(a->UsesMeleeRange()));
    }
    void Run(const Sample& s) {
        auto tasks=TaskInstanceCount(),threads=TaskThreadInstanceCount();
        sim.mSync.Init();
        auto owner=CreateAiAttacker(unit);
        a=static_cast<CAiAttackerImpl*>(owner.get());unit.mAttacker=a;
        for (U i=0;i<s.count;++i) Add(i,s);
        a->SetDesiredTarget(CAiTarget(&victim));
        for (U k=0;k<7;++k) {
            unit.GetAttributes().mFireState=EFireState(s.hold && k==3);
            if (k==2 || k==4) a->WeaponAt(s.toggle)->SetEnabled(k==4);
            army.stage.Tick();Print(U(a->mEvent));Trace(0);
            if (s.toggle) Trace(s.toggle);
        }
        a->SetDesiredTarget({});
        army.stage.Tick();
        Add(s.count,s);
        a->OnDestroy();unit.mAttacker=nullptr;
        owner.reset();army.stage.Tick();
        Check(!CAcquireTargetTask::InstanceCount() && !CFireWeaponTask::InstanceCount());
        Check(TaskInstanceCount()==tasks && TaskThreadInstanceCount()==threads);
        U digest[4]{};
        sim.mSync.Final(digest);
        for (auto word:digest) Print(word);
        Check(!victim.mWeakHead && !lua_gettop(L));
        lua_getglobal(L,"result");std::printf("[%s]",lua_tostring(L,-1));lua_pop(L,1);
        Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace addweapon
int main(int argc,char** argv) { return addweapon::Cases<addweapon::Native>(argc,argv); }
