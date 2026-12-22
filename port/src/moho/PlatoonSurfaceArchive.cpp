#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "PlatoonHunt.h"
#include "PlatoonLandAttack.h"
#include "PlatoonNavalAttack.h"
#include "Unit.h"
#include "gpg/RVectorType.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class T,class A> void Fields(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<T*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    if constexpr (std::is_base_of_v<PlatoonHuntTask,T>) {                     // 0x8dd570, 0x8dd6b0
        Value(*a,task.mMoving);
        Field(*a,task.mGoal);
        Value(*a,task.mSearchRadius);
    } else {
        Field(*a,task.mGoal);
        Field(*a,task.mPrevious);
        Field(*a,task.mNames);
        if constexpr (std::is_same_v<T,PlatoonLandAttackTask>) Field(*a,task.mRoute);
        Value(*a,task.mMoving);
        Value(*a,task.mSearchRadius);
        if constexpr (std::is_same_v<T,PlatoonLandAttackTask>) {              // 0x8df700, 0x8df890
            Field<WeakPtr<Unit>>(*a,task.mTarget);
            Value(*a,task.mTravelTime);
            Value(*a,task.mTargetTime);
            Value(*a,task.mMergeTime);
        } else {                                                              // 0x8e2d70, 0x8e2e80
            Value(*a,task.mCarrierTime);
            Value(*a,task.mMaxRange);
        }
    }
}
template<class T> void Plan(const char* name,const char* descriptor) {
    Register<T,false>(name,descriptor,Fields<T,ReadArchive>,Fields<T,WriteArchive>);
}
} // namespace

void RegisterSurface() {
    RTYPE_RegisterStringVector();
    RTYPE_RegisterVector<Vector3>(
        ".?AV?$vector@V?$Vector3@M@Wm3@@V?$allocator@V?$Vector3@M@Wm3@@@std@@@std@@");
    Plan<PlatoonHuntTask>("PlatoonHuntTask",".?AVPlatoonHuntTask@Moho@@");
    Plan<PlatoonNavalHuntTask>("PlatoonNavalHuntTask",".?AVPlatoonNavalHuntTask@Moho@@");
    Plan<PlatoonLandAttackTask>("PlatoonLandAttackTask",".?AVPlatoonLandAttackTask@Moho@@");
    Plan<PlatoonNavalAttackTask>("PlatoonNavalAttackTask",".?AVPlatoonNavalAttackTask@Moho@@");
}
} // namespace Moho::plan_archive
