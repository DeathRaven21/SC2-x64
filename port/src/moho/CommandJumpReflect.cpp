#include "CommandJump.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandMoveReflect.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;
using Jump=CUnitJumpTask;

void Describe(BlueprintType<Jump>& type) {                                    // 0x6e6680
    type.Defaults();
    type.Base<CCommandTask>();
    Jump sample;
    auto* listener=static_cast<Listener<EAiNavigatorEvent>*>(&sample);
    auto* event=RTYPE_Of<Listener<EAiNavigatorEvent>>();
    auto offset=int(std::uintptr_t(listener)-std::uintptr_t(&sample));
    type.AddBase({event->GetName(),event,offset});
    type.mVersion=1;
}

void Load(ReadArchive* a,void* p,int version,RRef*) {                          // 0x6e7130
    auto& task=*static_cast<Jump*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    ReadCommandTaskPointer(*a,task.mParent,&owner);
    a->Read(RTYPE_Of<WeakPtr<CUnitCommand>>(),static_cast<WeakPtr<CUnitCommand>*>(&task.mCommand),&owner);
    a->ReadBool(&task.mAirborne);
    a->ReadBool(&task.mRestore);
    a->ReadFloat(&task.mDistance);
    a->Read(RTYPE_Of<Vector3>(),&task.mDestination,&owner);
    a->Read(RTYPE_Of<Vector3>(),&task.mPreviousPosition,&owner);
    a->ReadInt(&task.mStillTicks);
    a->Read(RTYPE_Of<ERuleBPUnitCommandCaps>(),&task.mSavedCaps,&owner);
    a->Read(RTYPE_Of<std::vector<AbilityEnableState>>(),&task.mAbilities,&owner);
    if (version>0) a->Read(RTYPE_Of<ERuleBPUnitMovementType>(),&task.mMovement,&owner);
}
void Save(WriteArchive* a,void* p,int version,RRef*) {                         // 0x6e7300
    auto& task=*static_cast<Jump*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    WriteCommandTaskPointer(*a,task.mParent,&owner);
    a->Write(RTYPE_Of<WeakPtr<CUnitCommand>>(),static_cast<WeakPtr<CUnitCommand>*>(&task.mCommand),&owner);
    a->WriteBool(task.mAirborne);
    a->WriteBool(task.mRestore);
    a->WriteFloat(LoadX87(task.mDistance));
    a->Write(RTYPE_Of<Vector3>(),&task.mDestination,&owner);
    a->Write(RTYPE_Of<Vector3>(),&task.mPreviousPosition,&owner);
    a->WriteInt(task.mStillTicks);
    a->Write(RTYPE_Of<ERuleBPUnitCommandCaps>(),&task.mSavedCaps,&owner);
    a->Write(RTYPE_Of<std::vector<AbilityEnableState>>(),&task.mAbilities,&owner);
    if (version>0) a->Write(RTYPE_Of<ERuleBPUnitMovementType>(),&task.mMovement,&owner);
}
} // namespace

void COMMAND_RegisterJumpTask() {
    COMMAND_RegisterBuildTasks();
    CUnitCommand::RegisterReflection();
    UNIT_RegisterEnums();
    NAVIGATOR_RegisterEvents();
    ABILITY_RegisterEnableState();
    static BlueprintType<Jump> type("CUnitJumpTask",".?AVCUnitJumpTask@Moho@@",Describe);
    static SerSaveLoadHelper<Jump> fields(Load,Save);
}
} // namespace Moho
