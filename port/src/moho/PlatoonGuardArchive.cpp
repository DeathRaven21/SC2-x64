#include "PlatoonPlanArchive.h"
#include "AiSkirmishBase.h"
#include "ArchiveFields.h"
#include "PlatoonGuard.h"
#include "Unit.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

// Air 0x8c65b0/0x8c6640, land 0x8e0740/0x8e07d0, naval 0x8e3ca0/0x8e3d30.
template<class Plan,class A> void Base(A* a,void* p,int version,RRef*) {
    auto& guard=*static_cast<Plan*>(p);
    Field(*a,static_cast<PlatoonTask&>(guard));
    Field<WeakPtr<Unit>>(*a,guard.mTarget);
    if (!std::is_same_v<Plan,PlatoonAirGuardBaseTask> || version>1)
        Value(*a,guard.mTicks);
}

// 0x8e1be0 and 0x8e1ca0 put the range and return flag last, after the timer.
template<class A> void Expansion(A* a,void* p,int version,RRef*) {
    auto& guard=*static_cast<PlatoonExpansionGuardTask*>(p);
    Field(*a,static_cast<PlatoonTask&>(guard));
    TransferUnowned(*a,guard.mExpansion);
    Field<WeakPtr<Unit>>(*a,guard.mTarget);
    Value(*a,guard.mTicks);
    if (version>0) {
        Value(*a,guard.mRange);
        Value(*a,guard.mBacking);
    }
}
} // namespace

void RegisterGuards() {
    Register<PlatoonAirGuardBaseTask,false,2>(
        "PlatoonAirGuardBaseTask",".?AVPlatoonAirGuardBaseTask@Moho@@",
        Base<PlatoonAirGuardBaseTask,ReadArchive>,Base<PlatoonAirGuardBaseTask,WriteArchive>);
    Register<PlatoonLandGuardBaseTask,false>(
        "PlatoonLandGuardBaseTask",".?AVPlatoonLandGuardBaseTask@Moho@@",
        Base<PlatoonLandGuardBaseTask,ReadArchive>,Base<PlatoonLandGuardBaseTask,WriteArchive>);
    Register<PlatoonNavalGuardBaseTask,false>(
        "PlatoonNavalGuardBaseTask",".?AVPlatoonNavalGuardBaseTask@Moho@@",
        Base<PlatoonNavalGuardBaseTask,ReadArchive>,Base<PlatoonNavalGuardBaseTask,WriteArchive>);
    Register<PlatoonExpansionGuardTask,false,1>(
        "PlatoonLandGuardExpansionTask",".?AVPlatoonLandGuardExpansionTask@Moho@@",
        Expansion<ReadArchive>,Expansion<WriteArchive>);
}
} // namespace Moho::plan_archive