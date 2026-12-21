#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandCallTransport.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/CommandWaitForFerry.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "waitferry_fixture.h"
extern "C" {
#include <lua.h>
}

namespace waitferry {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory match,none;
    bool selected=false;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"TRANSPORTATION"));Show(0xaa);
        return selected?match:none;
    }
};
struct Transport : IAiTransport {
    bool IsTeleporter() const override { std::abort(); }
    bool IsTerminus() const override { std::abort(); }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Factory : CommandTaskFactory { using CommandTaskFactory::WaitForFerry; };
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    RUnitBlueprint bp{"ferry",&rules};
    Transport transport;
    Sim sim;
    Unit unit{&sim},beacon{&sim},carrier{&sim};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitWaitForFerryTask* task=nullptr;
    Native() {
        CScriptObject::Register(L);Check(!vm.Run(script,"@waitferry"));
        lua_getglobal(L,"passenger");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mRules=&rules;sim.mLua=L;
        bp.mBlueprintOrdinal=37;rules.match.mSet.Add(37);
        for (auto* u:{&unit,&beacon,&carrier}) u->mConstant.mBlueprint=&bp;
    }
    void Begin(Trial t) {
        unit.mUnknown9B2=false;
        unit.mUnitVariable.mUnknown20=t.Initial();
        beacon.mVariable.mUnknown115=t.DeadBeacon();
        carrier.mVariable.mUnknown115=t.DeadCarrier();
        carrier.mTransport=t.Interface()?&transport:nullptr;
        rules.selected=t.Category();
        beacon.mVariable.mTransform28.position={t.X(),7,t.Z()};
        NavigationGoal goal{{t.Cell(0),t.Cell(1),t.Cell(2),t.Cell(3)},
                            {t.Cell(4),t.Cell(5),t.Cell(6),t.Cell(7)}};
        goal.layer=ELayer(t.Cell(8));
        Factory factory;
        auto* target=t.NoBeacon()?nullptr:&beacon;
        task=dynamic_cast<CUnitWaitForFerryTask*>(factory.WaitForFerry(parent,goal,target));
        Check(task && thread.mTaskTop==task && task->mNext==&parent && task->mParent==&parent);
        Check(task->mResultOut==&parent.mResult && task->mBeacon.Get()==target);
        Check(!std::memcmp(&goal,&task->mGoal,sizeof(goal)));
    }
    void Assign(bool attached) {
        unit.mUnit784.Set(&carrier);
        unit.mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_Attached);
        if (attached) unit.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Attached;
    }
    void Attach(bool yes) { unit.mUnit77C.Set(yes?&carrier:nullptr); }
    void LoseBeacon() { beacon.mVariable.mUnknown115=true; }
    void Skip() { task->mUnknown24=7; }
    void State() {
        Show(unit.mUnitVariable.mUnknown20);Show(unit.mUnknown9B2);
        Show(unit.mBuildTarget.Get()==&beacon);Show(unit.mUnit784.Get()==&carrier);
        Show(unit.mUnit77C.Get()==&carrier);Show(parent.mResult);
    }
    int Step() {
        int delay=task->Execute();
        Show(delay);Show(task->mUnknown24);State();
        if (auto* child=dynamic_cast<CUnitMoveTask*>(thread.mTaskTop)) {
            Check(child->mParent==&parent && child->CTask::mNext==task && child->mResultOut==&parent.mResult);
            Show(1);Show(Bits(child->mGoal.x));Show(Bits(child->mGoal.y));Show(Bits(child->mRadiusSquared));
            delete child;
        } else if (auto* pickup=dynamic_cast<CUnitCallTransport*>(thread.mTaskTop)) {
            Check(pickup->mResultOut==&parent.mResult && pickup->mNext==task && pickup->mCarrier.Get()==&carrier);
            Show(2);Show(pickup->mUnknown24);Show(Bits(pickup->mTime));
            pickup->mBoarded=true;
            delete pickup;
        } else Show(0);
        Check(thread.mTaskTop==task);
        return delay;
    }
    void Finish() {
        delete task;
        State();
        Check(thread.mTaskTop==&parent && !beacon.IUnit::mWeakHead && !beacon.Entity::mWeakHead);
        Check(!carrier.IUnit::mWeakHead && !unit.mBuildTarget.Get() && !unit.mUnit784.Get());
        carrier.mTransport=nullptr;
        lua_getglobal(L,"events");std::puts(lua_tostring(L,-1));lua_settop(L,0);
        Check(!vm.Run("events=''","@reset"));
    }
};
} // namespace waitferry
int main(int argc,char** argv) {
    return waitferry::Cases<waitferry::Native>(argc,argv);
}
