#include "AttackerArchive.h"
#include "AiAttackerImpl.h"
#include "AniManipulatorFields.h"
#include "AttackerTaskReflect.h"
#include "CommandActionReflect.h"
#include "RWeakPtrType.h"
#include "Unit.h"
#include "WeaponArchive.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {          // 0x695dd0
    result->SetUnowned(REF_MakeDynamic(new CAiAttackerImpl),0);
}
void Delete(void* p) { delete static_cast<CAiAttackerImpl*>(p); }             // 0x69d060

UnitWeapon* ReadOwnedWeapon(ReadArchive& a,RRef& owner) {                     // 0x69d140
    auto* info=a.ReadPointer(&owner);
    if (!info->mObj) return nullptr;
    auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<UnitWeapon>());
    info->mState=kTrackOwned;
    return static_cast<UnitWeapon*>(ref.mObj);
}

// 0x696000, 0x695f00. Weapon and acquisition lists have separate counts.
// The stage and primary selection below must refer back to these same objects.
template<class T> void TransferList(ReadArchive& a,std::vector<std::unique_ptr<T>>& items) {
    unsigned count=0;
    a.ReadUInt(&count);
    if (count>0x3fffffffu) throw std::length_error("vector<T> too long");
    items.resize(count);
    for (auto& slot:items) {
        RRef owner{};
        T* next=nullptr;
        if constexpr (std::is_same_v<T,UnitWeapon>) next=ReadOwnedWeapon(a,owner);
        else ReadOwnedAcquisition(a,next,&owner);
        if (slot.get()!=next) slot.reset(next);
    }
}
template<class T> void TransferList(WriteArchive& a,const std::vector<std::unique_ptr<T>>& items) {
    a.WriteUInt(unsigned(items.size()));
    for (auto& slot:items) {
        RRef owner{};
        if constexpr (std::is_same_v<T,UnitWeapon>)
            a.WritePointer(REF_MakeDynamic(slot.get()),kTrackOwned,&owner);    // 0x69d0e0
        else WriteOwnedAcquisition(a,slot.get(),&owner);
    }
}

// 0x69f720, 0x69f8c0. Register the embedded stage before any task has a
// chance to name it. The implementation's CScriptObject is not a saved base.
template<class Archive> void Transfer(Archive* a,void* object,int,RRef*) {
    using namespace ani_fields;
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    auto& attacker=*static_cast<CAiAttackerImpl*>(object);
    if constexpr (reading) a->PreRegister(REF_Make(&attacker.mStage));
    else a->PreRegisterOwned(REF_Make(&attacker.mStage));
    Field<IAiAttacker>(*a,attacker);
    RRef unit{},primary{};
    if constexpr (reading) attacker.mUnit=RWeakPtrType<Unit>::ReadTarget(a,&unit);
    else RWeakPtrType<Unit>::WriteTarget(a,attacker.mUnit,&unit);
    TransferList(*a,attacker.mWeapons);
    TransferList(*a,attacker.mTargetTasks);
    Field(*a,attacker.mStage);
    Field<WeakPtr<CTaskThread>>(*a,attacker.mThread);
    Field(*a,attacker.mDesired);
    Field(*a,attacker.mEvent);
    Value(*a,attacker.mRetryTicks);
    if constexpr (reading) ReadUnitWeapon(*a,attacker.mPrimary,&primary);
    else WriteUnitWeapon(*a,attacker.mPrimary,&primary);
    Value(*a,attacker.mEnabled);
    Value(*a,attacker.mMelee);
}
} // namespace

void ATTACKER_RegisterReflection() {
    UNITWEAPON_RegisterReflection();
    ATTACKER_RegisterTasks();
    static SerConstructHelper<CAiAttackerImpl> constructor(Construct,Delete);
    static SerSaveLoadHelper<CAiAttackerImpl> fields(Transfer<ReadArchive>,Transfer<WriteArchive>);
}
} // namespace Moho
