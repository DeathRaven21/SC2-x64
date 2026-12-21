#include "cmdr_native.h"

namespace cmdr {
struct Head : Native {
    using Native::Native;
    PlatoonCommanderHeadTask* task=nullptr;
    void Begin() {
        auto& root=*platoon.mController;
        {
            PlatoonCommanderHeadTask child(root);
            Value(child.mCommander.Get()==&actor);
        }
        root.mType=ESKIRMISHPLATOONTASK_CommanderHead;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonCommanderHeadTask*>(root.mThread->mTaskTop);
        Check(task && !task->mReturning);
        if (q.Kind()==19) task->mPhase=2;
    }
    bool Step(int step) {
        Pending(step);
        int result=task->Execute();
        Value(result);Value(task->mPhase);Value(task->mReturning);
        Value(task->mCommander.Get()==&actor);
        Trace();
        auto* top=task->mThread->mTaskTop;
        Value(top!=task);
        if (top!=task) {
            auto& child=dynamic_cast<PlatoonEngineerBuildTask&>(*top);
            Check(child.mBuilder.Get()==&actor && child.mParentResult==&task->mResult);
        }
        return top==task && result!=kTaskDone;
    }
};
} // namespace cmdr
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    cmdr::Log log;
    gpg::GetLogBuffer()->AddTarget(&log);
    int result=cmdr::Cases<cmdr::Head>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&log);
    return result;
}
