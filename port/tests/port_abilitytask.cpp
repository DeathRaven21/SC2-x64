#include "ability_task_fixture.h"
#include "ability_runtime.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/CommandAbility.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandControl.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
extern "C" {
#include <lua.h>
}
namespace abilitytask {
using namespace Moho;
struct Attacker : IAiAttacker {
    modifiers::Catalog spec;
    UnitWeapon weapons[2];
    RWeaponBlueprint main{"main",&spec},aux{"aux",&spec};
    UnitWeapon* primary=nullptr;
    Attacker() {
        main.mLabel="main";aux.mLabel="aux";
        weapons[0].mAttributes.mBlueprint=&main;weapons[1].mAttributes.mBlueprint=&aux;
    }
    UnitWeapon* PrimaryWeapon() const override { Show(0xa0);return primary; }
    void SetPrimaryWeapon(UnitWeapon* w) override { Show(0xb0);primary=w; }
    void SetAttackEnabled(bool on) override { Show(0xe0+U(on)); }
    UnitWeapon* WeaponByLabel(const std::string& key) const override {
        std::printf("(%s)",key.c_str());
        return key=="main"?const_cast<UnitWeapon*>(&weapons[0]):key=="aux"?const_cast<UnitWeapon*>(&weapons[1]):nullptr;
    }
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
};
struct Effects : IEffectManager {
    struct Effect : IEffect {
        gpg::RType* GetClass() const override { std::abort(); }
        gpg::RRef GetDerivedObjectRef() override { std::abort(); }
        void SetParameter(unsigned,float) override { std::abort(); }
    };
    Entity* owner=nullptr;
    std::unique_ptr<Effect> active[2];
    U count=0;
    IEffect* CreateAttached(Entity& unit,int bone,const char* name,int army,bool flag) override {
        Check(&unit==owner && bone==-2 && army==-1 && flag && count<2);
        std::printf("{%s}",name);
        auto& e=active[count++];
        e=std::make_unique<Effect>();
        return e.get();
    }
    IEffect* CreateDetached(Entity&,int,const char*,int,bool) override { std::abort(); }
    void Destroy(IEffect& e) override {
        Show(0xe5);Check(active[0].get()==&e && e.mWeakHead);active[0].reset();
    }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native : CommandTaskFactory {
    ScriptState vm;
    lua_State* L=vm.Get();
    modifiers::Army army;
    Sim& sim=army.sim;
    modifiers::Catalog spec;
    RAbilityBlueprint bp{"other-base-name",&spec};
    Unit unit{&sim};
    CUnitCommand cmd;
    Attacker attacker;
    Effects effects;
    Agent agent;
    CUnitCommandQueue queue{&unit};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitAbilityTask* task=nullptr;
    CCommandTask* Attack(CCommandTask& p,const SCommandTarget& target,UnitWeapon* w) override {
        Check(&p==task && &target==&task->mTarget);
        const auto& v=target.mPosition;
        abilitytask::Attack(target.mType,Bits(v.x),Bits(v.y),Bits(v.z),
                           w==&attacker.weapons[1]?2:w?1:0);
        return nullptr;
    }
    explicit Native(const Data& d) {
        CUnitAbilityTask empty;
        Check(!empty.mBlueprint && empty.mTarget.mType==1 && empty.mTarget.mBone==-1);
        CScriptObject::Register(L);
        Check(!vm.Run(d.Script(),"@fixture"));
        // Direct x86 handler tests use the real exception tables. In the x64
        // VM, also throw after the method records its observable effects.
        if (d.id==2 && !d.module)
            Check(!vm.Run("actor.Launch=function(...) report(...) error('handled') end","@error"));
        lua_getglobal(L,"actor");Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        lua_getglobal(L,"data");cmd.mData=LuaObject(L,-1);lua_settop(L,0);
        sim.mLua=L;sim.mCommandTasks=this;sim.mEffects=&effects;effects.owner=&unit;
        unit.mArmy=&army;unit.mCommandQueue=&queue;queue.mDirty=false;unit.mAttacker=&attacker;
        attacker.primary=d.primary?&attacker.weapons[0]:nullptr;
        unit.mNavigationAgent=d.agent?&agent:nullptr;
        agent.mPriority=d.prior;agent.mSteering.mFlags21=0x22;agent.mSteering.mSpeed=4;
        unit.mUnitVariable.mPathMove=d.air?PMT_Air:PMT_Land_Medium;
        unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(d.caps);
        auto mask=[&](U j) { return std::uint64_t(d.flags[j])|(std::uint64_t(d.flags[j+1])<<32); };
        unit.mUnitVariable.mUnknown20=mask(8);
        unit.mUnitVariable.mAbilities.resize(1);
        auto& info=unit.mUnitVariable.mAbilities[0];
        info.mBlueprint=&bp;info.mEnabled=true;bp.mResourceId.mName="alpha";
        bp.mRunScript="Launch";bp.mScriptModule=d.module?"mod.lua":"";
        bp.mWeapons.mNewPrimaryWeapon=d.replace?"aux":"";bp.mWeapons.mAttackWithWeapon="aux";
        bp.mCommandType=EAbilityCommandType(d.mode);bp.mCooldown=d.cooldown;
        bp.mDuration=d.duration;bp.mMaxRange=d.range;
        bp.mCooldownOnDeactivation=d.coolAfter;bp.mDeactivateOnInterrupt=d.interrupt;
        bp.mRemoveBuffsOnDeactivate=d.remove;
        bp.mRefreshUIOnActivate=d.uiActivate;bp.mRefreshUIOnDeactivate=d.uiDeactivate;
        bp.mAI={d.disableAttack,d.enableAttack,d.ignore};
        bp.mWeapons.mAttackOnActivate=d.attack;
        bp.mCommands.mRestoreCommandCapsOnDeactivate=d.restoreCaps;
        bp.mCommands.mClearCommandQueueOnActivate=d.clear;
        bp.mNavigation={int(d.start),d.restorePush};
        bp.mEnableOnActivate=mask(0);bp.mDisableOnActivate=mask(2);
        bp.mEnableOnDeactivate=mask(4);bp.mDisableOnDeactivate=mask(6);
        auto cap=[&](U j){ return ERuleBPUnitCommandCaps(d.flags[j]); };
        bp.mCommands.mOnActivate={cap(3),cap(4)};bp.mCommands.mOnDeactivate={cap(5),cap(6)};
        if (d.require) {
            bp.mActivationConditions.resize(1);
            bp.mActivationConditions[0].mConditionType=EAACT_Resource;
        }
        bp.mResource.mOnActivate={1,0,"Mass",""};
        bp.mResource.mOnDeactivate={0,2,"","Energy"};
        army.economy.mTotals.mValues[0].mMass=float(d.source);
        bp.mBuffs.assign(buffs,buffs+d.count);
        if (d.change) {
            bp.mAbilityStateChange.mOnActivate.mDisable={"ALPHA"};
            bp.mAbilityStateChange.mRestoreStatesOnDeactivate=true;
        }
        if (d.emit) {
            RAbilityBlueprintEffectDefinition def{1,{},{"emitter"},true,false};
            bp.mEffects.mOnActivate={def};bp.mEffects.mOnDeactivate={def};
        }
        bp.mEffects.mRemoveEffectsOnDeactivate=d.save;
        cmd.mTarget=SCommandTarget(gpg::Vector3{3,4,0});
        if (d.id==3) {
            CUnitCommand other;
            Check(!vm.Run("slot=setmetatable({AbilitySlot='other'},{__index={AbilityId='alpha'}})","@slot"));
            lua_getglobal(L,"slot");other.mData=LuaObject(L,-1);lua_pop(L,1);
            info.mName="other";
            Check(SelectCommandAbility(unit,other.mData,true)==&info);
            CUnitAbilityTask missing(nullptr,unit,sim,other);
            Check(!missing.mBlueprint && missing.mUnknown24==2 && missing.Execute()==kTaskDone);
        }
        Tick(d.tick);
        if (d.id==3) {
            cmd.mVariable.mType=UNITCOMMAND_Ability;
            auto& caps=unit.GetAttributes().mCommandCaps;
            caps=ERuleBPUnitCommandCaps(caps|RULEUCC_Ability);
            task=dynamic_cast<CUnitAbilityTask*>(CreateTask(d.root?nullptr:&parent,unit,cmd));
        } else task=dynamic_cast<CUnitAbilityTask*>(Ability(d.root?nullptr:&parent,unit,sim,cmd));
        Check(task && task->mBlueprint==&bp && task->mCommand==&cmd && !task->mResultOut);
        Check(d.root?!task->mThread:thread.mTaskTop==task);
    }
    void Tick(U tick) { sim.mTick=int(tick); }
    U Phase() const { return task->mUnknown24; }
    int Step() {
        int result=task->Execute();
        Show(result);
        if (task->mThread && thread.mTaskTop!=task) {
            auto* child=dynamic_cast<CUnitMoveTask*>(thread.mTaskTop);
            Check(child && child->mParent==task);
            Show(Bits(child->mGoal.x));Show(Bits(child->mGoal.y));Show(Bits(child->mRadiusSquared));
            delete child;
            Check(thread.mTaskTop==task);
        }
        State();
        return result;
    }
    void State() {
        auto& item=unit.mUnitVariable.mAbilities[0];
        Show(item.mActivationTick);Show(item.mCooldownTick);Show(item.mState);
        Show(U(item.mEnabled)|(U(item.mActivated)<<8));Show(item.mCommandTask!=nullptr);
        auto bits=std::uint64_t(unit.mUnitVariable.mUnknown20);
        Show(U(bits));Show(U(bits>>32));Show(unit.GetAttributes().mCommandCaps);
        Show(unit.mVariable.mUnknown116);Show(Bits(army.economy.mTotals.mValues[0].mMass));
        Show(Bits(army.economy.mGiven.mEnergy));
        Show(agent.mSteering.mFlags21);Show(Bits(agent.mSteering.mSpeed));Show(agent.mPriority);
        Show(queue.mDirty);Show(attacker.primary==&attacker.weapons[1]?2:attacker.primary?1:0);
        if (task) {
            Show(Phase());Show(task->mSavedCaps);Show(task->mPushClass);
            Show(U(task->mEffects.size()));Show(U(task->mAbilities.size()));
        }
    }
    void Drop() {
        delete task;task=nullptr;State();
        for (auto& e:effects.active) Check(!e || !e->mWeakHead);
        Check(!lua_gettop(L));lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace abilitytask

int main(int argc,char** argv) {
    Moho::ECON_RegisterReflection();Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    return abilitytask::Cases<abilitytask::Native>(argc,argv);
}
