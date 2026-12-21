#include "engoutpost_fixture.h"
#include "skirm_idle_native.h"
#include "../src/moho/PlatoonEngineerExpansion.h"

namespace outpost {
using namespace aibrain64;
struct Native : skirmidle::Native {
    AiSkirmishBase old;
    PlatoonEngineerExpansionBaseTask* task=nullptr;
    explicit Native(Case t) : skirmidle::Native(t,false) {
        sim.mRules=&rules;
        bp.mBlueprintId="uul0002";
        bp.mBlueprintOrdinal=44;
        old.mState->mBrain=&game.self;
        auto& s=*base.mState;
        s.mActive=t.Active();
        s.mNeedEngineer=t.Needs();
        s.mEngineerLimit=int(t.Limit());
    }
    void Start(Case t) {
        auto* platoon=army.MakePlatoon("","");
        for (U i=0;i<t.Count();++i) {
            auto& u=units[i];
            if (t.Home(i)) {
                old.UnitCompleted(u);
                u.mSkirmishItem=&item;
            }
            u.mVariable.mUnknown115=t.Dead(i);
            u.mUnknown1A1=t.Removed(i);
            platoon->Assign(u,ESquadClass((i+trial.i)%6));
        }
        auto& root=*platoon->mController;
        root.mType=ESKIRMISHPLATOONTASK_EngineerExpansionBase;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonEngineerExpansionBaseTask*>(root.mThread->mTaskTop);
        Check(task && task->mParentResult==&root.mResult);
    }
    void Step() {
        Value(task->Execute());
        Value(task->mPhase);
        Value(*task->mParentResult);
        Value(base.mState->mEngineerCount);
        Value(base.mState->mNeedEngineer);
        Value(base.Count(units[0]));
        Value(old.Count(units[0]));
        for (auto& u:units) {
            Value(u.mSkirmishBase==&base?1:u.mSkirmishBase==&old?2:0);
            Value(base.mState->mEngineers->Contains(u));
        }
    }
};
} // namespace outpost

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return outpost::Run<outpost::Native>(argc,argv);
}
