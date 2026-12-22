#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "PlatoonTeleport.h"
#include "PlatoonTransportAttack.h"
#include "PlatoonTransportTask.h"
#include "PlatoonUnitAbility.h"
#include "SkirmishEnums.h"
#include "Unit.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class T,class A> void Fields(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<T*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    if constexpr (std::is_same_v<T,PlatoonTransportAttackTask>) {             // 0x902de0, 0x902e80
        Value(*a,task.mMoving);
        Field(*a,task.mGoal);
        Value(*a,task.mSearchRadius);
    } else if constexpr (std::is_same_v<T,PlatoonTransportTask>) {            // 0x9067d0, 0x906940
        Field(*a,task.mGoal);
        Field(*a,task.mPickup);
        Field(*a,task.mBase);
        // The stream reverses the first two flags and defers the saved
        // platoon flag until after both timers.
        Value(*a,task.mFlag65);
        Value(*a,task.mApproaching);
        Value(*a,task.mLoading);
        Value(*a,task.mFlying);
        Value(*a,task.mTimeout);
        Value(*a,task.mElapsed);
        Value(*a,task.mSaved12F);
        Field(*a,task.mPassengers);
    } else if constexpr (std::is_same_v<T,PlatoonUseTeleportTask>) {          // 0x906ad0, 0x906be0
        Field(*a,task.mGoal);
        Field<WeakPtr<Unit>>(*a,task.mGate);
        Field(*a,task.mSquad);
        Value(*a,task.mSaved12F);
        Value(*a,task.mApproaching);
        Value(*a,task.mLoading);
    } else if constexpr (std::is_same_v<T,PlatoonTeleporterResetTask>) {      // 0x906d00, 0x906d80
        Field<WeakPtr<Unit>>(*a,task.mGate);
    } else {                                                                  // 0x90a4b0, 0x90a5c0
        static_assert(std::is_same_v<T,PlatoonUseAbilityTask>);
        Field<WeakPtr<Unit>>(*a,task.mUnit);
        if constexpr (std::is_same_v<A,ReadArchive>) a->ReadString(&task.mAbility);
        else a->WriteString(task.mAbility);
        Field(*a,task.mTargets);
        Value(*a,task.mRadius);
        if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUInt(&task.mThreshold);
        else a->WriteUInt(task.mThreshold);
        EnumField<ESkirmishOperatorType>(*a,task.mComparison);
    }
}
template<class T> void Plan(const char* name,const char* descriptor) {
    Register<T,false>(name,descriptor,Fields<T,ReadArchive>,Fields<T,WriteArchive>);
}
} // namespace

void RegisterTravel() {
    ENTITYSET_RegisterReflection();
    ENTITYCATEGORY_RegisterReflection();
    Plan<PlatoonTransportAttackTask>("PlatoonTransportAttackTask",".?AVPlatoonTransportAttackTask@Moho@@");
    Plan<PlatoonTransportTask>("PlatoonTransportTask",".?AVPlatoonTransportTask@Moho@@");
    Plan<PlatoonUseTeleportTask>("PlatoonUseTeleportTask",".?AVPlatoonUseTeleportTask@Moho@@");
    Plan<PlatoonTeleporterResetTask>("PlatoonTeleporterResetTask",".?AVPlatoonTeleporterResetTask@Moho@@");
    Plan<PlatoonUseAbilityTask>("PlatoonUseAbilityTask",".?AVPlatoonUseAbilityTask@Moho@@");
}
} // namespace Moho::plan_archive
