#include "CommandAbility.h"
#include "AbilityBlueprint.h"
#include "AiAttacker.h"
#include "CommandControl.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "LuaUtility.h"
#include "LuaVectors.h"
#include "NavigationAgent.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "gpg/Log.h"
#include <climits>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct Stack {
    lua_State* state;
    int top=lua_gettop(state);
    ~Stack() { lua_settop(state,top); }
};

void Push(lua_State* state,const LuaObject& obj) {
    if (!obj.PushArgument(state).State()) lua_pushnil(state);
}
LuaObject Imported(lua_State* state,const char* path,const char* method) {
    if (!state) throw std::logic_error("ability needs a simulation Lua state");
    Stack restore{state};
    auto module=LuaImport(state,path);
    if (!module.Push() || !lua_istable(state,-1)) throw LuaRuntimeError(std::string("cannot import ")+path);
    lua_pushstring(state,method);
    lua_rawget(state,-2); // 0x46f3a0 -> 0xecbce0 -> 0x518180
    return LuaObject(state,-1);
}
void Call(lua_State* state,int argc) {
    if (lua_pcall(state,argc,0,0)) {
        const char* text=lua_tostring(state,-1);
        throw LuaRuntimeError(text?text:"");
    }
}
void Buffs(lua_State* state,Unit& unit,const RAbilityBlueprint& bp,const char* method) {
    // The module and method are looked up even for an empty list.
    auto callback=Imported(state,"/lua/sim/Buff.lua",method);
    for (const auto& name:bp.mBuffs) {
        Stack restore{state};
        Push(state,callback);
        Push(state,unit.Table());
        lua_pushstring(state,name.c_str());
        Call(state,2);                                                        // 0x6b67f0
    }
}

void RunAbility(CUnitAbilityTask& task,const char* phase,bool activate=false) {
    auto* state=task.mSim->mLua;
    auto& unit=*task.mUnit;
    auto& bp=*task.mBlueprint;
    if (!state) throw std::logic_error("ability needs a simulation Lua state");
    Stack restore{state};
    if (!bp.mScriptModule.empty()) {
        auto method=Imported(state,bp.mScriptModule.c_str(),"OnAbility");
        auto blueprint=bp.GetLuaObject(state);
        Push(state,method);
        Push(state,unit.Table());
        Push(state,blueprint);
        lua_pushstring(state,phase);
        Call(state,3);                                                        // 0x6b6470
        return;
    }

    // The unit callback gets a position on activation only. Unlike the
    // module callback, all three unit wrappers handle a Lua runtime error.
    LuaObject position;
    if (activate) position=SCR_VectorObject(state,task.mTarget.Position(false));
    auto blueprint=bp.GetLuaObject(state);
    ScopedWeakPtr<Unit> alive(&unit);
    try {
        auto method=unit.Get(bp.mRunScript.c_str());
        if (!alive.Get() || !method.PushArgument(state).State() || !lua_toboolean(state,-1)) return;
        Push(state,unit.Table());
        Push(state,blueprint);
        lua_pushstring(state,phase);
        if (activate) Push(state,position);
        Call(state,activate?4:3);                                             // 0x6b82d0, 0x6b8180
    } catch (const LuaRuntimeError&) {}
}

void ChangeStates(Unit& unit,std::uint64_t enable,std::uint64_t disable) {
    auto& bits=unit.mUnitVariable.mUnknown20;
    bits=static_cast<long long>((std::uint64_t(bits)|enable)&~disable);
}
void ChangeCaps(Unit& unit,const RAbilityBlueprintCommandEvent& event) {
    auto& caps=unit.GetAttributes().mCommandCaps;
    caps=ERuleBPUnitCommandCaps((caps|event.mEnable)&~event.mDisable);
}
void Steering(Unit& unit,bool active) {
    auto* agent=unit.mNavigationAgent;
    if (unit.mUnitVariable.mPathMove==PMT_Air || !agent) return;
    auto& steering=agent->mSteering;
    if (active) { steering.mFlags21|=1;steering.mSpeed=0; }
    else steering.mFlags21&=~1u;
}
int Ticks(float seconds) {
    // floor(seconds * 10.0f) with a single-precision product and the
    // original indefinite result for an out-of-range FISTP.
    float scaled=seconds*10.f;
    return scaled>=0.f && scaled<0x1p31f ? int(scaled):INT_MIN;
}
} // namespace

CCommandTask* CommandTaskFactory::Ability(CCommandTask* parent,Unit& unit,Sim& sim,CUnitCommand& command) {
    return new CUnitAbilityTask(parent,unit,sim,command);                       // 0x6b2ea0
}
CUnitAbilityTask::CUnitAbilityTask(CCommandTask* parent,Unit& unit,Sim& sim,CUnitCommand& command)
    : CCommandTask(parent?parent->mThread:nullptr,&unit,&sim,nullptr),
      mCommand(&command),mTarget(command.mTarget) {
    auto* item=SelectCommandAbility(unit,command.mData,false);
    if (!item || !item->mBlueprint) { mUnknown24=2;return; }
    mBlueprint=item->mBlueprint;
    item->Activate(sim.mTick);
    if (mBlueprint->mCommandType==EACT_Toggle) item->mCommandTask=this;
    item->SetState(EAST_Activated);
}
UnitAbilityInfo* CUnitAbilityTask::Find() const {
    return mUnit && mBlueprint ? FindUnitAbility(*mUnit,mBlueprint->mResourceId.mName):nullptr;
}
CUnitAbilityTask::~CUnitAbilityTask() {
    auto* item=Find();
    if (!item) return;
    if (mBlueprint->mDeactivateOnInterrupt && mUnknown24<2) {
        try {
            RunAbility(*this,"interrupt");                                    // 0x6b6590
            Undo();
        } catch (const std::exception& e) {
            // C++ destructors cannot propagate a missing host or Lua module.
            gpg::LOG_Printf("ability interrupt cleanup failed: %s",e.what());
        }
        item=Find();
        if (!item) return;
        item->SetState(mBlueprint->mCooldown>0 ? EAST_Interrupted:EAST_Ready);
    }
    item->ResetTimers();
    item->mCommandTask=nullptr;
}
int CUnitAbilityTask::Execute() {
    // A slot-only order can pass the gate, while the constructor looks up
    // only AbilityId. The original would dereference a missing record.
    if (!mBlueprint || !mSim || !mUnit) return kTaskDone;
    switch (mUnknown24) {
    case 0: return Begin();
    case 1: return Activate();
    case 2: return Deactivate();
    case 3: return Finish();
    default: return kTaskDone;
    }
}

int CUnitAbilityTask::Begin() {
    auto& bp=*mBlueprint;
    auto& unit=*mUnit;
    auto* item=Find();
    if (!item) return kTaskDone;
    if (!ApplyAbilityResources(unit,bp,bp.mResource.mOnActivate) && bp.HasCondition(EAACT_Resource)) {
        mUnknown24=2;
        return kTaskDone;
    }
    if (!bp.mCooldownOnDeactivation && bp.mCooldown>0) item->StartCooldown(mSim->mTick);
    ChangeStates(unit,bp.mEnableOnActivate,bp.mDisableOnActivate);
    if (bp.mAI.mIgnoreSteeringWhileActive) Steering(unit,true);
    if (bp.mCommands.mRestoreCommandCapsOnDeactivate) mSavedCaps=unit.GetAttributes().mCommandCaps;
    ChangeCaps(unit,bp.mCommands.mOnActivate);
    if (bp.mAbilityStateChange.mRestoreStatesOnDeactivate) CaptureAbilityStates(unit,mAbilities);
    ApplyAbilityStates(unit,bp.mAbilityStateChange.mOnActivate);
    if (bp.mCommands.mClearCommandQueueOnActivate && unit.mCommandQueue) unit.mCommandQueue->Clear();
    Buffs(mSim->mLua,unit,bp,"ApplyBuff");
    if (bp.mWeapons.mRestoreOriginalWeaponStates) CaptureAbilityWeapons(unit,mWeapons);
    ApplyAbilityWeapons(unit,bp.mWeapons.mOnActivate);
    if (auto* attacker=unit.mAttacker;attacker && !bp.mWeapons.mNewPrimaryWeapon.empty()) {
        if (auto* old=attacker->PrimaryWeapon()) mPrimaryLabel=old->mAttributes.Label();
        if (auto* next=attacker->WeaponByLabel(bp.mWeapons.mNewPrimaryWeapon.c_str()))
            attacker->SetPrimaryWeapon(next);
    }
    if (bp.mAI.mDisableAttackOnActivate && unit.mAttacker) unit.mAttacker->SetAttackEnabled(false);
    EmitAbilityEffects(*mSim,unit,bp.mEffects.mOnActivate,bp.mEffects.mRemoveEffectsOnDeactivate?&mEffects:nullptr);
    if (auto* agent=unit.mNavigationAgent;agent && bp.mNavigation.mCollisionPushClassOverride>0) {
        if (bp.mNavigation.mRestorePushClassOverride) mPushClass=agent->mPriority;
        agent->mPriority=std::uint8_t(bp.mNavigation.mCollisionPushClassOverride);
    }
    if (bp.mRefreshUIOnActivate) unit.mVariable.mUnknown116=true;
    ++mUnknown24;
    if (bp.mMaxRange>0) {
        const auto target=mTarget.Position(false);
        const auto& pos=unit.GetPosition();
        float dx=pos.x-target.x,dy=pos.y-target.y,dz=pos.z-target.z;
        if (draw::Sqrt((dz*dz+dy*dy)+dx*dx)>bp.mMaxRange) {
            if (!mThread) throw std::logic_error("out-of-range ability requires a task thread");
            CreateMoveWithinTask(*this,mTarget.Position(false),bp.mMaxRange);
            return 1;
        }
    }
    return Activate();
}

int CUnitAbilityTask::Activate() {
    ++mUnknown24;
    RunAbility(*this,"activate",true);                                         // 0x6b68c0
    auto& bp=*mBlueprint;
    if (bp.mWeapons.mAttackOnActivate) {
        auto* factory=dynamic_cast<CommandTaskFactory*>(mSim->mCommandTasks);
        if (!factory) throw std::logic_error("ability needs an attack command factory");
        factory->Attack(*this,mTarget,mUnit->WeaponByLabel(bp.mWeapons.mAttackWithWeapon));
    }
    if (bp.mCommandType==EACT_Toggle) return kTaskWait;
    return bp.mDuration>0 ? Ticks(bp.mDuration):1;
}

int CUnitAbilityTask::Deactivate() {
    RunAbility(*this,"deactivate");                                            // 0x6b6b50
    Undo();
    ++mUnknown24;
    auto* item=Find();
    if (item && mBlueprint->mCooldown>0) {
        auto elapsed=int(unsigned(mSim->mTick)-unsigned(item->mCooldownTick));
        auto cooldown=Ticks(mBlueprint->mCooldown);
        if (cooldown>elapsed) return int(unsigned(cooldown)-unsigned(elapsed));
    }
    return Finish();
}
int CUnitAbilityTask::Finish() {
    if (auto* item=Find()) item->SetState(EAST_Ready);
    ++mUnknown24;
    return kTaskDone;
}

void CUnitAbilityTask::Undo() {
    auto& unit=*mUnit;
    auto& bp=*mBlueprint;
    if (bp.mCooldownOnDeactivation) {
        if (auto* item=Find()) {
            item->SetActivationTick(mSim->mTick);
            item->StartCooldown(mSim->mTick);
        }
    }
    ChangeStates(unit,bp.mEnableOnDeactivate,bp.mDisableOnDeactivate);
    if (bp.mAI.mIgnoreSteeringWhileActive) Steering(unit,false);
    ChangeCaps(unit,bp.mCommands.mOnDeactivate);
    if (bp.mCommands.mRestoreCommandCapsOnDeactivate) {
        auto& caps=unit.GetAttributes().mCommandCaps;
        caps=ERuleBPUnitCommandCaps(caps|mSavedCaps);
    }
    ApplyAbilityStates(unit,bp.mAbilityStateChange.mOnDeactivate);
    if (bp.mAbilityStateChange.mRestoreStatesOnDeactivate) RestoreAbilityStates(unit,mAbilities);
    ApplyAbilityResources(unit,bp,bp.mResource.mOnDeactivate);
    if (bp.mRemoveBuffsOnDeactivate) Buffs(mSim->mLua,unit,bp,"RemoveBuff");
    if (bp.mWeapons.mRestoreOriginalWeaponStates) RestoreAbilityWeapons(unit,mWeapons);
    ApplyAbilityWeapons(unit,bp.mWeapons.mOnDeactivate);
    if (auto* attacker=unit.mAttacker;attacker && !bp.mWeapons.mNewPrimaryWeapon.empty() && !mPrimaryLabel.empty()) {
        if (auto* old=attacker->WeaponByLabel(mPrimaryLabel)) attacker->SetPrimaryWeapon(old);
    }
    if (bp.mAI.mEnableAttackOnDeactivate && unit.mAttacker) unit.mAttacker->SetAttackEnabled(true);
    EmitAbilityEffects(*mSim,unit,bp.mEffects.mOnDeactivate,nullptr);
    if (bp.mEffects.mRemoveEffectsOnDeactivate) RemoveAbilityEffects(*mSim,mEffects);
    if (bp.mNavigation.mRestorePushClassOverride && mPushClass && unit.mNavigationAgent)
        unit.mNavigationAgent->mPriority=mPushClass;
    if (bp.mRefreshUIOnDeactivate) unit.mVariable.mUnknown116=true;
}
} // namespace Moho
