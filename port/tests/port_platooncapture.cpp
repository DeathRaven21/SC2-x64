#include "platoon_order_host.h"
#include "platoon_capture_fixture.h"
#include "../src/moho/PlatoonCapture.h"

namespace pcapture {
struct Native : porder::Native {
    PlatoonEngineerCaptureTask* task=nullptr;
    explicit Native(Trial trial) : porder::Native(trial) {
        for (int i=0;i<N;++i) catalog.capture.mSet.Add(32+i);
        auto& target=units[N-1];
        game.enemy.mConstant.mIndex=1;
        if (trial.t%3) target.mArmy=&game.enemy;
        target.mVariable.mTransform28.position={8,3,5};
        target.GetAttributes().mUnknownB5=(trial.t%7)!=1;
        platoon.mController=std::make_unique<RootPlatoonTask>(platoon);
    }
    void Child(int index) {
        task=new PlatoonEngineerCaptureTask(*platoon.mController,index>=0?units+index:nullptr);
        Check(platoon.mController->mThread->mTaskTop==task);
    }
    void Phase(int n) { task->mPhase=n; }
    void Dead(int n) { units[n].mVariable.mUnknown115=true; }
    void Trace() {
        Value(task->Execute());Value(task->mPhase);
        for (auto* p:{task->mBuilder.Get(),task->mTarget.Get()}) Value(p?p->GetId().value:0);
    }
    void Close() {
        platoon.mController.reset();
        Check(PlatoonTask::InstanceCount()==0);
    }
};
} // namespace pcapture
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return pcapture::Cases<pcapture::Native>(argc>1?std::atoi(argv[1]):256);
}
