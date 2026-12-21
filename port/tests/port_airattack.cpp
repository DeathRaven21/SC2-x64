#include "classic_platoon.h"
#include "airattack_fixture.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/PlatoonAirAttack.h"

namespace classic {
struct Air : Native {
    PlatoonAirAttackTask* task;
    AiSkirmishGlobalUtility schedule{sim};
    explicit Air(Scenario s) : Native(s) {
        task=dynamic_cast<PlatoonAirAttackTask*>(root.mThread->mTaskTop);
        Check(task);
        Value(Bits(task->mSearchRadius));
        AirSearch h{t};
        task->mGoal=Vec(t.Goal());task->mPhase=h.Phase();task->mMoving=t.Moving();
        task->mMergeTime=t.MergeTime();task->mTravelTime=t.TravelTime();
        task->mTargetTime=h.TargetTime();task->mCarrierTime=h.CarrierTime();
        if (t.Current()) task->mTarget.Set(units+2);
        blip.mSource.Set(units+2);
        if (t.Candidate()) recon.mOrdered.push_back(&blip);
        schedule.mLastPlatoonTick=h.LastTick();
        sim.mSkirmish=&schedule;
    }
    bool Step(int j) {
        if (j==1 && t.Killed()) units[2].mVariable.mUnknown115=true;
        auto r=task->Execute();
        Value(r);Value(task->mPhase);
        auto* target=task->mTarget.Get();
        Value(target?target->mConstant.mEntity.value:0);
        Show(task->mGoal);Show(task->mPrevious);Value(task->mMoving);
        for (auto v:{task->mMergeTime,task->mTravelTime,task->mTargetTime,task->mCarrierTime}) Value(Bits(v));
        Value(schedule.mLastPlatoonTick);Value(schedule.mPlatoonQueue.size());
        TraceCommands();
        sim.mTick+=r;
        return !CarrierBuild(task);
    }
};
} // namespace classic
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return classic::Cases<classic::Air>(argc>1?std::atoi(argv[1]):720,4);
}
