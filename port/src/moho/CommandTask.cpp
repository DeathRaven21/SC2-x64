#include "CommandTask.h"
#include "BlueprintType.h"
#include "InstanceCounter.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
InstanceCounter commandTasks{"class Moho::CCommandTask"};                      // 0x653f00
}
int CommandTaskInstanceCount() { return commandTasks.Update(0); }

const char* AiResultName(EAiResult result) {
    switch (result) {
    case AIRESULT_Unknown: return "Unknown";
    case AIRESULT_Success: return "Success";
    case AIRESULT_Fail: return "Fail";
    case AIRESULT_Ignored: return "Ignored";
    default: return "AIRESULT_???";
    }
}

// The blank constructor leaves the result word untouched on x86. Keep it
// initialized until a constructor or loader supplies the result.
CCommandTask::CCommandTask() : CTask(nullptr) {
    commandTasks.Update(1);
}
CCommandTask::CCommandTask(CTaskThread* thread,Unit* unit,Sim* sim,EAiResult* result)
    : CTask(thread),mUnit(unit),mSim(sim),mResultOut(result) {
    commandTasks.Update(1);
    if (mResultOut) *mResultOut=AIRESULT_Unknown;
}
CCommandTask::CCommandTask(CCommandTask& parent)
    : CCommandTask(parent.mThread,parent.mUnit,parent.mSim,&parent.mResult) {}
CCommandTask::~CCommandTask() { commandTasks.Update(-1); }

gpg::ReadArchive& ReadCommandTaskPointer(gpg::ReadArchive& a,CCommandTask*& out,gpg::RRef* owner) { // 0x61b070
    auto* p=a.ReadPointer(owner);
    if (p->mObj)
        out=static_cast<CCommandTask*>(gpg::REF_UpcastStatic({p->mObj,p->mType},gpg::RTYPE_Of<CCommandTask>()).mObj);
    else out=nullptr;
    return a;
}
gpg::WriteArchive& WriteCommandTaskPointer(gpg::WriteArchive& a,CCommandTask* p,gpg::RRef* owner) { // 0x61b0d0
    a.WritePointer(gpg::REF_MakeDynamic(p),gpg::kTrackUnowned,owner);
    return a;
}

void COMMANDTASK_RegisterTypes() {
    TASK_RegisterReflection();
    detail::RegisterSerializedEnum<EAiResult>("EAiResult",".?AW4EAiResult@Moho@@");
    static BlueprintType<CCommandTask> type("CCommandTask",".?AVCCommandTask@Moho@@",
        [](auto& t) { t.template Base<CTask>(); });                           // 0x6d86a0
}
} // namespace Moho
