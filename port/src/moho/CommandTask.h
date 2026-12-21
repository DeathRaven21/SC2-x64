#pragma once
#include "Task.h"

namespace gpg {
class ReadArchive;
class WriteArchive;
struct RRef;
}

namespace Moho {
class Unit;
class Sim;

enum EAiResult : int {
    AIRESULT_Unknown,AIRESULT_Success,AIRESULT_Fail,AIRESULT_Ignored
};
const char* AiResultName(EAiResult);                                          // 0x6d3c60

// 0x13649b0. Execute stays abstract. The thread and result destination
// outlive the task. A child created from another task writes its result
// into the parent, leaving the parent's own destination unchanged.
class CCommandTask : public CTask {
public:
    CCommandTask();                                                           // 0x651ca0
    CCommandTask(CTaskThread*,Unit*,Sim*,EAiResult*);                           // 0x6d3ca0
    explicit CCommandTask(CCommandTask& parent);                              // 0x6d3d50
    CCommandTask(const CCommandTask&)=delete;
    CCommandTask& operator=(const CCommandTask&)=delete;
    ~CCommandTask() override;                                                 // 0x6d3e00

    Unit* mUnit=nullptr;                                                      // +0x1c
    Sim* mSim=nullptr;
    int mUnknown24=0;
    EAiResult* mResultOut=nullptr;
    EAiResult mResult=AIRESULT_Unknown;
};

int CommandTaskInstanceCount();
gpg::ReadArchive& ReadCommandTaskPointer(gpg::ReadArchive&,CCommandTask*&,gpg::RRef* owner);
gpg::WriteArchive& WriteCommandTaskPointer(gpg::WriteArchive&,CCommandTask*,gpg::RRef* owner);
void COMMANDTASK_RegisterTypes();

} // namespace Moho
