#include "guardassist_fixture.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiSiloBuild.h"
#include "../src/moho/CommandGuard.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitWeapon.h"
extern "C" {
#include <lua.h>
}

namespace assist {
using namespace Moho;
struct Rules final : RRuleGameRules {
    EntityCategory values[8];
    const Trial* t=nullptr;
    Rules() {
        for (U i=0;i<8;++i)
            for (U j=0;j<3;++j) if (i&(1u<<j)) values[i].mSet.Add(j);
    }
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override { return values[t->Mask(name)]; }
};
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Builder final : CAiBuilderImpl {
    RUnitBlueprint* site=nullptr;
    const RUnitBlueprint* NearestSite(SOCellPos& p) const override {
        Show(0x70);p={9,14};return site;
    }
    void RemoveSite(SOCellPos p) override { Check(p.x==9 && p.z==14);Show(0x71); }
};
struct Guns final : IAiAttacker {
    mutable UnitWeapon weapons[3];
    const Trial* t=nullptr;
    unsigned WeaponCount() const override { return t->count; }
    UnitWeapon* WeaponAt(unsigned i) const override { return weapons+i; }
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    Entity* ChooseTarget(UnitWeapon& w,const Candidates& list,float range,bool flag) override {
        Check(range==20 && !flag && list.size()==1);
        auto i=U(&w-weapons);Show(0x80+i);
        return i==t->chosen?list[0].Get():nullptr;
    }
};
struct Native : CommandTaskFactory {
    STIMap map{32,32};
    void Record(CCommandTask& parent,U kind,Entity* target) {
        Check(&parent==&task);
        Show(0xa0+kind);Show(target==&ward?1:target==&focus?2:0);
    }
    CCommandTask* Attack(CCommandTask& parent,const SCommandTarget& t,UnitWeapon* w) override {
        Check(!w);Record(parent,1,t.mEntity.Get());return nullptr;
    }
    CCommandTask* Repair(CCommandTask& parent,Unit& unit) override {
        Record(parent,2,&unit);return nullptr;
    }
    CCommandTask* Capture(CCommandTask& parent,const SCommandTarget& t) override {
        Record(parent,3,t.mEntity.Get());return nullptr;
    }
    CCommandTask* Reclaim(CCommandTask& parent,const SCommandTarget& t) override {
        Record(parent,4,t.mEntity.Get());return nullptr;
    }
    CCommandTask* MobileBuild(CCommandTask& parent,RUnitBlueprint& product,const gpg::Vector3& p,
                              const Quaternionf& q,const gpg::Vector3& offset) override {
        Check(&product==&child && q.w==1 && !q.x && !q.y && !q.z && !offset.x && !offset.y && !offset.z);
        Record(parent,5,nullptr);Vec(&p);return nullptr;
    }
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Sim sim;
    Army armies[2];
    RUnitBlueprint bp{"guard",&rules},other{"ward",&rules},child{"focus",&rules};
    Unit unit{&sim},ward{&sim},focus{&sim};
    CUnitMotion motion{focus};
    Agent agent;
    CAiSiloBuildImpl silo;
    Guns guns;
    Builder builder;
    CUnitCommand cmd;
    CUnitCommandQueue queue{&unit};
    CUnitGuardTask task;
    Native() {
        Check(!vm.Run(source,"@guardassist"));
        lua_getglobal(L,"ward");
        Check(ward.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        lua_getglobal(L,"item");
        Check(focus.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        sim.mCommandTasks=this;sim.mMap=&map;
        armies[0].mConstant.mIndex=0;armies[1].mConstant.mIndex=1;
        child.mFootprint={3,2,1,0,0,0,0};
        sim.mRules=&rules;
        bp.mBlueprintOrdinal=0;other.mBlueprintOrdinal=1;child.mBlueprintOrdinal=2;
        bp.mAI.mGuardScanRadius=20;
        unit.mConstant.mBlueprint=&bp;ward.mConstant.mBlueprint=&other;focus.mConstant.mBlueprint=&child;
        unit.mArmy=ward.mArmy=armies;
        unit.mCommandQueue=&queue;queue.mCommands.emplace_back(&cmd);
        unit.mAttacker=&guns;
        ScopedWeakPtr<Entity> weak(&focus);
        auto& targets=unit.mGuardState->targets;
        targets.InsertRange(targets.end(),&weak,&weak+1);
        Check(!task.mUnit && !task.mFollow && task.mLastCell.x==-1 && task.mLastCell.z==-1);
        task.mUnit=&unit;task.mSim=&sim;task.mFollow=true;task.mGuarded.Set(&ward);
        ward.mVariable.mTransform28.position={12,2,8};
        ward.mConstant.mEntity={1003};
        cmd.mVariable.mType=UNITCOMMAND_Guard;
    }
    ~Native() { task.mUnit=nullptr;queue.mCommands.clear(); }
    void Step(const Trial& d) {
        rules.t=guns.t=&d;
        unit.mUnknown9AF=d.bypass;
        unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(d.caps);
        unit.mBuilder=d.builder?&builder:nullptr;
        builder.site=d.site?&child:nullptr;
        for (U i=0;i<3;++i) guns.weapons[i].mEnabled=d.enabled&(1u<<i);
        ward.mVariable.mUnknown114=d.building;
        ward.mVariable.mUnknown1C[0]=d.damaged?5:10;ward.mVariable.mUnknown1C[1]=10;
        ward.mVariable.mUnknown64=d.partial?.5f:1;
        ward.mVariable.mLayer=d.fly?LAYER_Air:LAYER_Land;
        ward.mUnitVariable.mUnknown20=d.State()+(static_cast<long long>(d.High())<<32);
        ward.mUnitVariable.mUnknown2C[0]=.75f;
        ward.GetAttributes().mUnknownB6=d.repairable;
        ward.mUnitVariable.mFlags68[3]=d.blocked;
        ward.mSiloBuild=d.siloBusy?&silo:nullptr;
        ward.mNavigationAgent=d.moving?&agent:nullptr;
        agent.mUnknown28=int(d.mode);
        other.mAir.mCanFly=d.fly;
        other.mPhysics.mFuelUseTime=d.needsFuel?12:1;
        ward.mBuildTarget.Set(d.focus?&focus:nullptr);
        focus.mArmy=armies+d.foreign;
        focus.mUnitMotion=d.childMobile?&motion:nullptr;
        focus.mVariable.mUnknown1C[0]=d.childDamaged?5:10;focus.mVariable.mUnknown1C[1]=10;
        focus.mVariable.mUnknown114=d.childBuilding;
        focus.mUnitVariable.mFlags68[3]=d.childBlocked;
        focus.mUnitVariable.mUnknown20=d.childSilo?1ll<<44:0;
        focus.mSiloBuild=d.childSilo?&silo:nullptr;
        lua_pushboolean(L,d.active);lua_setglobal(L,"active");
        cmd.mVariable.mTarget.mPosition={d.exact?12.f:12.125f,16,8};
        Show(task.MatchesGuardPosition(ward));
        Show(task.AttackTarget()==&focus);
        SOCellPos p{};
        Show(task.RebuildTarget(p)==&child);Show(p.x);Show(p.z);
        Show(task.ReclaimTarget()==&focus);
        auto* target=task.SupportTarget();
        Show(target==&ward?1:target==&focus?2:0);
        lua_getglobal(L,"hits");Show(U(lua_tonumber(L,-1)));lua_pop(L,1);
        ward.mVariable.mUnknown115=d.dead;
        queue.ResetDirty();cmd.mDirty=false;
        queue.Retarget(0,&ward);
        Show(queue.Dirty());Show(cmd.mDirty);Show(cmd.mTarget.mEntity.Get()==&ward);
        Show(cmd.mVariable.mTarget.mEntity.value);
        ward.mVariable.mUnknown115=false;
        bp.mAI.mRepairBeforeAttack=d.repairFirst;
        unit.SetGuardTarget(&ward);
        task.mUnknown24=3;
        Show(U(task.Execute()));
        Show(task.mUnknown24);
        Show(unit.HasState(UNITSTATE_GuardBusy));Show(unit.GuardTarget()==&ward);
        unit.SetGuardTarget(nullptr);
    }
};
} // namespace assist
int main(int argc,char** argv) { return assist::Run<assist::Native>(argc,argv); }