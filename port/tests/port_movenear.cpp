#include "platoon_order_host.h"
#include "movenear_fixture.h"
#include "../src/moho/PlatoonMoveNear.h"

namespace porder {
struct Near : Native {
    PlatoonMoveNearTask* task;
    explicit Near(NearCase t) : Native(t.Scene()) {
        for (int j=0;j<N;++j) {
            auto p=t.Position(j);
            units[j].mVariable.mTransform28.position={p.x,p.y,p.z};
        }
        auto p=t.Goal();
        auto& root=platoon.mController;
        root=std::make_unique<RootPlatoonTask>(platoon);
        task=new PlatoonMoveNearTask(*root,{p.x,p.y,p.z},ESquadClass(t.Squad()),t.Radius());
        Check(task==root->mThread->mTaskTop && task->mPlatoon==&platoon);
        for (float v:{task->mGoal.x,task->mGoal.y,task->mGoal.z,task->mRadius}) Value(Bits(v));
        Value(task->mSquad);
    }
    void Step(int phase) {
        task->mPhase=phase;
        Value(task->Execute());
        Value(task->mPhase);
        Value(task->mCommands.size());
    }
};
} // namespace porder

int main(int argc,char** argv) {
    return porder::NearCases<porder::Near>(argc>1?std::atoi(argv[1]):1024);
}
