#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "PlatoonAirAttack.h"
#include "PlatoonCarrierBuild.h"
#include "Unit.h"
#include "gpg/RVectorType.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

// 0x8c5490, 0x8c55f0. The last two times are in a different order on disk.
template<class A> void Attack(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<PlatoonAirAttackTask*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    Field<WeakPtr<Unit>>(*a,task.mTarget);
    Field(*a,task.mGoal);
    Field(*a,task.mPrevious);
    Field(*a,task.mNames);
    Value(*a,task.mMoving);
    Value(*a,task.mSearchRadius);
    Value(*a,task.mMergeTime);
    Value(*a,task.mTravelTime);
    Value(*a,task.mCarrierTime);
    Value(*a,task.mTargetTime);
}

// 0x8c7380, 0x8c7400. The carrier's working cargo set is not serialized.
template<class A> void Build(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<PlatoonCarrierBuildTask*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    Field<WeakPtr<Unit>>(*a,task.mCarrier);
}
} // namespace

void RegisterAir() {
    RTYPE_RegisterStringVector();
    Register<PlatoonAirAttackTask,false>("PlatoonAirAttackTask",".?AVPlatoonAirAttackTask@Moho@@",
        Attack<ReadArchive>,Attack<WriteArchive>);
    Register<PlatoonCarrierBuildTask,false>("PlatoonCarrierBuildTask",".?AVPlatoonCarrierBuildTask@Moho@@",
        Build<ReadArchive>,Build<WriteArchive>);
}
} // namespace Moho::plan_archive
