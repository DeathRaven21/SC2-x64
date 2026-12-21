#include "AiAttackerImpl.h"
#include "EntityScript.h"
#include "InstanceCounter.h"
#include "Unit.h"
#include "WeaponBlueprint.h"
#include <cmath>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
InstanceCounter acquireTasks{"class Moho::CAcquireTargetTask"};

void NotifyTarget(Unit& unit,const SCommandTarget& target) {                   // 0x69ce40, 0x69e4f0
    ScopedWeakPtr<Entity> alive(&unit);
    auto callback=unit.Get("OnAttackerSetDesiredTarget");
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && unit.Table().Push()) {
        auto* e=target.mEntity.Get();
        if (!e || !e->Table().PushArgument(L).State()) lua_pushnil(L);
        lua_pcall(L,2,0,0);
    }
    lua_settop(L,top);
}
} // namespace

int CAcquireTargetTask::InstanceCount() { return acquireTasks.Update(0); }
CAcquireTargetTask::CAcquireTargetTask() : CAcquireTargetTask(nullptr,nullptr) {}
CAcquireTargetTask::CAcquireTargetTask(CAiAttackerImpl* attacker,UnitWeapon* weapon)
    : CTask(nullptr),mWeapon(weapon),mAttacker(attacker),mUnit(weapon?weapon->mUnit:nullptr) {
    acquireTasks.Update(1);
}
CAcquireTargetTask::~CAcquireTargetTask() { acquireTasks.Update(-1); }

int CAcquireTargetTask::Interval() const {
    // The x87 conversion returns INT_MIN on overflow.
    float ticks=std::ceil(mWeapon->mBlueprint->mTargetCheckInterval*10.f);
    return ticks>1 && ticks<0x1p31f ? int(ticks):1;
}

void CAcquireTargetTask::WakeForTarget() {
    if (!mWeapon->mEnabled) return;
    int pending=0;
    if (mAttacker->DesiredTarget().mType==STITARGET_None) {
        const auto& bp=*mWeapon->mBlueprint;
        pending=bp.mAutoInitiateAttackCommand ? 2:Interval();
    }
    Wake(pending,false);
}

CAiAttackerImpl::~CAiAttackerImpl() {
    for (auto& task:mTargetTasks) task.reset();
    if (auto* thread=mThread.Get()) thread->RemoveAllTasks();
    for (auto& weapon:mWeapons) weapon.reset();
}
gpg::RType* CAiAttackerImpl::GetClass() const { return gpg::RTYPE_Of<CAiAttackerImpl>(); }
gpg::RRef CAiAttackerImpl::GetDerivedObjectRef() { return {this,GetClass()}; }

void CAiAttackerImpl::PushToLua(lua_State* L) const {
    if (!Table().PushArgument(L).State()) lua_pushnil(L);
}

UnitWeapon* CAiAttackerImpl::WeaponAt(unsigned index) const {
    return index<mWeapons.size()?mWeapons[index].get():nullptr;
}
UnitWeapon* CAiAttackerImpl::WeaponByLabel(const std::string& name) const {
    for (auto& weapon:mWeapons)
        if (weapon && weapon->mAttributes.Label()==name.c_str()) return weapon.get();
    return nullptr;
}

void CAiAttackerImpl::OnDestroy() {
    auto count=WeaponCount();
    for (unsigned i=0;i<count;++i) if (auto* w=WeaponAt(i)) CallEntityMethod(*w,"OnDestroy");
}
void CAiAttackerImpl::OnHaltFire() {
    for (unsigned i=0;i<WeaponCount();++i) if (auto* w=WeaponAt(i)) CallEntityMethod(*w,"OnHaltFire");
}
bool CAiAttackerImpl::HasTarget() const {
    for (auto& w:mWeapons) if (w && w->mTarget.mType!=STITARGET_None) return true;
    return false;
}
void CAiAttackerImpl::SetEvent(EAiAttackerEvent event) {
    if (mEvent==event) return;
    mEvent=event;
    Notify(event);
}
void CAiAttackerImpl::SetTargetTaskWaiting(UnitWeapon& weapon,bool wait) {
    for (auto& task:mTargetTasks) {
        if (!task || task->mWeapon!=&weapon) continue;
        if (!wait) task->Wake(0,false);
        else if (auto* thread=task->mThread) thread->StartWaiting();
        return;
    }
}

void CAiAttackerImpl::SetDesiredTarget(const SCommandTarget& target) {
    mDesired=target;
    ScopedWeakPtr<CScriptObject> alive(this);
    if (mUnit) NotifyTarget(*mUnit,target);
    if (!alive.Get()) return;
    for (unsigned i=0;i<WeaponCount();++i) {
        auto* w=WeaponAt(i);
        if (!w || (w->mTarget.mType!=STITARGET_Position &&
                   w->mTarget.Resolve()==target.Resolve())) continue;
        w->SetTarget({});
        if (!alive.Get()) return;
        w=WeaponAt(i);
        if (w && w->mBlueprint->mNeedPrep && target.IsValid()) w->OnGotTarget();
        if (!alive.Get()) return;
    }
    for (auto& task:mTargetTasks) {
        if (!task) continue;
        auto* bp=task->mWeapon->mBlueprint;
        if (!bp || !bp->mManualFire) task->WakeForTarget();
    }
    SetEvent({});
}
} // namespace Moho
