#include "ai_brain_lua.h"
#include "platoontask_fixture.h"
#include "../src/moho/CommandNavigation.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/PlatoonTask.h"
#include "../src/moho/Unit.h"

namespace platoontask {
using namespace aibrain64;
struct Native final : PlatoonTaskFactory,AiSkirmishBase {
    EntityDB db;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    CTaskStage stage;
    Unit units[count];
    CUnitCommand target[2];
    std::unique_ptr<CPlatoon> platoon;
    RootPlatoonTask* root=nullptr;
    const int taskBaseline=TaskInstanceCount(); // Native units construct their own embedded tasks.
    Native() {
        sim.mEntities=&db;
        brain.mTaskStages[5]=&stage;
    }
    void Start(RootPlatoonTask& parent,ESkirmishPlatoonTaskType kind) override {
        Check(&parent==root && !parent.mPhase);
        std::printf("P%u ",U(kind));
    }
    void UnitIdle(Unit& unit) override {
        Check(unit.mSkirmishBase==this);
        std::printf("I%u ",unit.GetId().value);
    }
    void Empty() {
        RootPlatoonTask blank;
        Check(blank.mType==NoPlatoonTask && !blank.mThread && !blank.mPlatoon && !blank.mSim);
    }
    void Init(U i) {
        platoon=std::make_unique<CPlatoon>();
        platoon->mSim=&sim;
        platoon->mArmy=&army;
        for (U k=0;k<count;++k) {
            auto& unit=units[k];
            unit.mPlatoon=nullptr;
            unit.mConstant.mEntity.value=Id(k);
            unit.mSkirmishBase=(i+k)%3 ? this:nullptr;
            if (k<=i%count) platoon->Assign(unit,ESquadClass(k%4));
            Print(platoon->Contains(unit));
        }
        platoon->mController=std::make_unique<RootPlatoonTask>(*platoon,this);
        root=platoon->mController.get();
        Check(root->mPlatoon==platoon.get() && root->mSim==&sim);
        Check(!root->mPhase && !root->mParentResult && !root->mResult);
        root->mCommands.reserve(9);
        for (U j=0;j<9;++j)
            root->mCommands.emplace_back(LiveLink(i,j) ? target+j%2:nullptr);
        root->PruneCommands();
        for (auto& c:root->mCommands) Print(c.Get()==target ? 1:c.Get()==target+1 ? 2:0);
        for (auto& t:target) {
            for (auto* p=t.mWeakHead;p;p=p->mNext)
                Print(U(static_cast<ScopedWeakPtr<CUnitCommand>*>(p)-root->mCommands.data()));
            std::printf(".");
        }
        root->PruneCommands();
        Print(U(root->mCommands.size()));
    }
    void Select(U type) { platoon->SetTaskType(ESkirmishPlatoonTaskType(type)); }
    void Tick() { stage.Tick(); }
    void Resume() { root->Resume(); }
    void Counters() const {
        Print(PlatoonTask::InstanceCount());
        Print(TaskInstanceCount()-taskBaseline);
        Print(TaskThreadInstanceCount());
    }
    void Dump() {
        auto* thread=root->mThread;
        auto* top=thread->mTaskTop;
        Print(platoon->TaskType());
        Print(root->mPhase);
        Print(thread->mWaiting);
        Print(thread->mPending);
        Counters();
        if (top!=root) {
            auto* child=dynamic_cast<PlatoonWaitTask*>(top);
            Check(child && child->mParentResult==&root->mResult);
            Check(child->mPlatoon==platoon.get() && child->mSim==&sim);
            Print(child->mPhase);
        }
        std::printf("|");
    }
    void Release() {
        platoon.reset();
        for (auto& unit:units) unit.mPlatoon=nullptr;
        Tick();
        Check(stage.mRunning.Empty() && stage.mWaiting.Empty());
        Check(!target[0].mWeakHead && !target[1].mWeakHead);
        Counters();
    }
};
} // namespace platoontask

int main(int argc,char** argv) {
    return platoontask::Run<platoontask::Native>(argc,argv);
}
