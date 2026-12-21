#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "PlatoonCommander.h"
#include "Unit.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class Plan,class A> void Fields(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<Plan*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    if constexpr (std::is_same_v<Plan,PlatoonWaitTask>) {                     // 0x90b250, 0x90b2b0
        Value(*a,task.mSeconds);
    } else {
        Field<WeakPtr<Unit>>(*a,task.mCommander);
        if constexpr (std::is_same_v<Plan,PlatoonCommanderHeadTask>) {         // 0x8caa40, 0x8caad0
            Value(*a,task.mReturning);
        } else {                                                             // 0x8ca7b0, 0x8ca8f0
            Field<WeakPtr<Unit>>(*a,task.mTarget);
            Value(*a,task.mRadius);
            Value(*a,task.mReturning);
            Value(*a,task.mHunker);
            Value(*a,task.mOvercharge);
            Value(*a,task.mEscapePod);
            Value(*a,task.mRogueNanites);
            for (auto* id:{&task.mHunkerId,&task.mOverchargeId,&task.mEscapePodId,&task.mNanitesId}) {
                if constexpr (std::is_same_v<A,ReadArchive>) a->ReadString(id);
                else a->WriteString(*id);
            }
        }
    }
}
} // namespace

void RegisterCommander() {
    Unit::RegisterReflection();
    Register<PlatoonCommanderTask>("PlatoonCommanderTask",".?AVPlatoonCommanderTask@Moho@@",
        Fields<PlatoonCommanderTask,ReadArchive>,Fields<PlatoonCommanderTask,WriteArchive>);
    Register<PlatoonCommanderHeadTask>("PlatoonCommanderHeadTask",".?AVPlatoonCommanderHeadTask@Moho@@",
        Fields<PlatoonCommanderHeadTask,ReadArchive>,Fields<PlatoonCommanderHeadTask,WriteArchive>);
    Register<PlatoonWaitTask>("PlatoonWaitTask",".?AVPlatoonWaitTask@Moho@@",
        Fields<PlatoonWaitTask,ReadArchive>,Fields<PlatoonWaitTask,WriteArchive>);
}
} // namespace Moho::plan_archive
