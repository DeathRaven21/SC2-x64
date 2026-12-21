#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "BoundsReflect.h"
#include "PlatoonCapture.h"
#include "PlatoonEngineerExpansion.h"
#include "PlatoonEngineerReclaim.h"
#include "PlatoonEngineerSupport.h"
#include "Unit.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

// The expansion controller saves only the common task. The original
// omits the patrol's stationary counter and the reclaim task's target.
template<class T,class A> void Fields(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<T*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    if constexpr (!std::is_same_v<T,PlatoonEngineerExpansionBaseTask>) {
        Field<WeakPtr<Unit>>(*a,task.mBuilder);
        if constexpr (std::is_same_v<T,PlatoonEngineerCaptureTask>)
            Field<WeakPtr<Unit>>(*a,task.mTarget);
        if constexpr (std::is_same_v<T,PlatoonEngineerPatrolTask> ||
                      std::is_same_v<T,PlatoonEngineerReclaimTask>)
            Field(*a,task.mPosition);
    }
}
} // namespace

void RegisterEngineers() {
    Unit::RegisterReflection();
    BOUNDS_RegisterReflection();
    // 0x8cb940, 0x8cb9c0
    Register<PlatoonEngineerAssistTask,false>(
        "PlatoonEngineerAssistTask",".?AVPlatoonEngineerAssistTask@Moho@@",
        Fields<PlatoonEngineerAssistTask,ReadArchive>,Fields<PlatoonEngineerAssistTask,WriteArchive>);
    // 0x8ce960, 0x8cea10
    Register<PlatoonEngineerCaptureTask,false>(
        "PlatoonEngineerCaptureTask",".?AVPlatoonEngineerCaptureTask@Moho@@",
        Fields<PlatoonEngineerCaptureTask,ReadArchive>,Fields<PlatoonEngineerCaptureTask,WriteArchive>);
    // 0x8cf400, 0x8cf440
    Register<PlatoonEngineerExpansionBaseTask,false>(
        "PlatoonEngineerExpansionBaseTask",".?AVPlatoonEngineerExpansionBaseTask@Moho@@",
        Fields<PlatoonEngineerExpansionBaseTask,ReadArchive>,Fields<PlatoonEngineerExpansionBaseTask,WriteArchive>);
    // 0x8d12c0, 0x8d1370
    Register<PlatoonEngineerPatrolTask,false>(
        "PlatoonEngineerPatrolTask",".?AVPlatoonEngineerPatrolTask@Moho@@",
        Fields<PlatoonEngineerPatrolTask,ReadArchive>,Fields<PlatoonEngineerPatrolTask,WriteArchive>);
    // 0x8d1ff0, 0x8d20a0
    Register<PlatoonEngineerReclaimTask,false>(
        "PlatoonEngineerReclaimTask",".?AVPlatoonEngineerReclaimTask@Moho@@",
        Fields<PlatoonEngineerReclaimTask,ReadArchive>,Fields<PlatoonEngineerReclaimTask,WriteArchive>);
    // 0x8d33a0, 0x8d3420
    Register<PlatoonEngineerRepairUnfinishedTask,false>(
        "PlatoonEngineerRepairUnfinishedTask",".?AVPlatoonEngineerRepairUnfinishedTask@Moho@@",
        Fields<PlatoonEngineerRepairUnfinishedTask,ReadArchive>,Fields<PlatoonEngineerRepairUnfinishedTask,WriteArchive>);
}
} // namespace Moho::plan_archive
