#include "CommandBuild.h"
#include "BlueprintType.h"
#include "CommandDispatchImpl.h"
#include "RWeakPtrType.h"
#include "SimReflect.h"
#include "Unit.h"

namespace Moho {
int CUnitGetBuiltTask::Execute() {
    if (mUnknown24==0) {
        if (mUnit->IsBeingBuilt()) return 1;
        if (!mUnit->HasUnitMotion()) return kTaskDone;
        mUnknown24=1;
    }
    if (mUnknown24==1 && mUnit->mParent.Get()) return 1;
    return kTaskDone;
}

std::unique_ptr<IAiCommandDispatch> CreateCommandDispatch(Unit& unit,CUnitCommandQueue* queue) {
    auto dispatcher=std::make_unique<IAiCommandDispatchImpl>(unit,queue);
    // Construction attaches the child to the stack as an owned task.
    new CUnitGetBuiltTask(*dispatcher);                                        // 0x6d6160
    return dispatcher;
}

std::unique_ptr<IAiCommandILDispatch> CreateCommandILDispatch(Unit& unit) {
    return std::make_unique<IAiCommandILDispatchImpl>(unit);
}

namespace {
using namespace gpg;

void LoadCommandTask(ReadArchive* archive,void* p,int,RRef*) {                // 0x6d3bb0, 0x6d93d0
    auto& t=*static_cast<CCommandTask*>(p);
    archive->PreRegister(REF_Make(&t.mResult));                               // 0x6d9cb0
    RRef owner{};
    archive->Read(RTYPE_Of<CTask>(),static_cast<CTask*>(&t),&owner);
    t.mUnit=RWeakPtrType<Unit>::ReadTarget(archive,&owner);
    ReadSim(*archive,t.mSim,&owner);
    archive->ReadInt(&t.mUnknown24);
    archive->Read(RTYPE_Of<EAiResult>(),&t.mResult,&owner);
    t.mResultOut=RWeakPtrType<EAiResult>::ReadTarget(archive,&owner);         // 0x6d9e50
}

void SaveCommandTask(WriteArchive* archive,void* p,int,RRef*) {               // 0x6d3bc0, 0x6d94d0
    auto& t=*static_cast<CCommandTask*>(p);
    archive->PreRegisterOwned(REF_Make(&t.mResult));
    RRef owner{};
    archive->Write(RTYPE_Of<CTask>(),static_cast<CTask*>(&t),&owner);
    RWeakPtrType<Unit>::WriteTarget(archive,t.mUnit,&owner);
    WriteSim(*archive,t.mSim,&owner);
    archive->WriteInt(t.mUnknown24);
    archive->Write(RTYPE_Of<EAiResult>(),&t.mResult,&owner);
    archive->WritePointer(REF_Make(t.mResultOut),kTrackUnowned,&owner);
}

void LoadBuildTask(ReadArchive* a,void* p,int,RRef*) {                         // 0x6d6070, 0x6d9600
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CUnitGetBuiltTask*>(p),&owner);
}

void SaveBuildTask(WriteArchive* a,void* p,int,RRef*) {                        // 0x6d60c0, 0x6d9640
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CUnitGetBuiltTask*>(p),&owner);
}
} // namespace

void COMMAND_RegisterBuildTasks() {
    COMMANDTASK_RegisterTypes();
    Unit::RegisterReflection();
    SIM_RegisterReflection();
    static SerSaveLoadHelper<CCommandTask> base(LoadCommandTask,SaveCommandTask);
    static BlueprintType<CUnitGetBuiltTask> type("CUnitGetBuiltTask",".?AVCUnitGetBuiltTask@Moho@@",
        [](auto& t) { t.Defaults(); t.template Base<CCommandTask>(); });
    static SerSaveLoadHelper<CUnitGetBuiltTask> fields(LoadBuildTask,SaveBuildTask);
}
} // namespace Moho
