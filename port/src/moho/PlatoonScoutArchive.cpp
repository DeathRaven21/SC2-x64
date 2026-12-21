#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "BoundsReflect.h"
#include "PlatoonEngineer.h"
#include "PlatoonScout.h"
#include "Unit.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class Plan,class A> void Fields(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<Plan*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    if constexpr (std::is_same_v<Plan,PlatoonEngineerBuildTask>) {            // 0x8cdbe0, 0x8cdd10
        Field<WeakPtr<Unit>>(*a,task.mBuilder);
        Field(*a,task.mSite);
        Field(*a,task.mFacing);
        Field(*a,task.mPrevious);
        if constexpr (std::is_same_v<A,ReadArchive>) a->ReadString(&task.mBuilding);
        else a->WriteString(task.mBuilding);
        Value(*a,task.mAttempts);
    } else {
        Field(*a,task.mDestination);                                           // 0x8dad50, 0x8dadd0
        if constexpr (std::is_same_v<Plan,PlatoonLandScoutTask>) {            // 0x8dae60, 0x8daf20
            // The vector precedes the weak slot on the wire.
            Field<WeakPtr<Unit>>(*a,task.mTarget);
            Value(*a,task.mSearchRadius);
        }
    }
}
} // namespace

void RegisterScouts() {
    BOUNDS_RegisterReflection();
    Register<PlatoonEngineerBuildTask>("PlatoonEngineerBuildTask",".?AVPlatoonEngineerBuildTask@Moho@@",
        Fields<PlatoonEngineerBuildTask,ReadArchive>,Fields<PlatoonEngineerBuildTask,WriteArchive>);
    // Neither scout has a construction helper. The archive allocates these
    // through the ordinary reflected constructor before loading the fields.
    Register<PlatoonAirScoutTask,false>("PlatoonAirScoutTask",".?AVPlatoonAirScoutTask@Moho@@",
        Fields<PlatoonAirScoutTask,ReadArchive>,Fields<PlatoonAirScoutTask,WriteArchive>);
    Register<PlatoonLandScoutTask,false>("PlatoonLandScoutTask",".?AVPlatoonLandScoutTask@Moho@@",
        Fields<PlatoonLandScoutTask,ReadArchive>,Fields<PlatoonLandScoutTask,WriteArchive>);
}
} // namespace Moho::plan_archive
