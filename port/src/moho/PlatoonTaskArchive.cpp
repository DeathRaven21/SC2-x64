#include "PlatoonTaskArchive.h"
#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "Platoon.h"
#include "PlatoonTask.h"
#include "SerializedEnum.h"
#include "SimReflect.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

// A child can point into its parent's record. Register the embedded result
// before loading the task stack, so that a nested read resolves this address.
template<class Archive> void Task(Archive* a,void* p,int,RRef*) {             // 0x901610, 0x901740
    auto& task=*static_cast<PlatoonTask*>(p);
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    if constexpr (reading) a->PreRegister(REF_Make(&task.mResult));
    else a->PreRegisterOwned(REF_Make(&task.mResult));
    Field(*a,static_cast<CTask&>(task));
    Field(*a,task.mCommands);
    TransferUnowned(*a,task.mPlatoon);
    RRef sim{};
    if constexpr (reading) ReadSim(*a,task.mSim,&sim);
    else WriteSim(*a,task.mSim,&sim);
    Value(*a,task.mPhase);
    Field(*a,task.mResult);
    TransferUnowned(*a,task.mParentResult);
}

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {               // 0x901010
    out->SetUnowned(REF_MakeDynamic(new RootPlatoonTask),0);
}
template<class Archive> void Root(Archive* a,void* p,int,RRef*) {             // 0x9018b0, 0x901930
    auto& task=*static_cast<RootPlatoonTask*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    Field(*a,task.mType);
}
} // namespace

void PLATOON_RegisterTasks() {
    CPlatoon::RegisterReflection();
    TASK_RegisterReflection();
    COMMAND_RegisterList();
    SKIRMISH_RegisterEnums();
    SIM_RegisterReflection();
    detail::RegisterSerializedEnum<EPlatoonResult>(
        "EPlatoonResult",".?AW4EPlatoonResult@Moho@@","",nullptr,0);
    static BlueprintType<PlatoonTask> base(
        "PlatoonTask",".?AVPlatoonTask@Moho@@",[](auto& t){t.template Base<CTask>();});
    static SerSaveLoadHelper<PlatoonTask> fields(Task<ReadArchive>,Task<WriteArchive>);
    static BlueprintType<RootPlatoonTask> root(
        "RootPlatoonTask",".?AVRootPlatoonTask@Moho@@",[](auto& t){t.template Base<PlatoonTask>();});
    static SerConstructHelper<RootPlatoonTask> create(
        Construct,[](void* p){delete static_cast<RootPlatoonTask*>(p);});
    static SerSaveLoadHelper<RootPlatoonTask> control(Root<ReadArchive>,Root<WriteArchive>);
    plan_archive::RegisterAir();
    plan_archive::RegisterStructures();
    plan_archive::RegisterSurface();
    plan_archive::RegisterSilos();
    plan_archive::RegisterTravel();
    plan_archive::RegisterCommander();
    plan_archive::RegisterScouts();
    plan_archive::RegisterNeural();
    plan_archive::RegisterEngineers();
    plan_archive::RegisterGuards();
}
} // namespace Moho
