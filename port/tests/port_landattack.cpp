#include "classic_platoon.h"
#include "../src/moho/PlatoonLandAttack.h"

namespace classic {
struct Land : Native {
    PlatoonLandAttackTask* task;
    explicit Land(Scenario s) : Native(s) {
        task=dynamic_cast<PlatoonLandAttackTask*>(root.mThread->mTaskTop);
        Check(task);
        Value(Bits(task->mSearchRadius));
        task->mGoal=Vec(t.Goal());task->mPhase=t.Phase();task->mMoving=t.Moving();
        task->mTravelTime=t.TravelTime();task->mMergeTime=t.MergeTime();task->mTargetTime=t.TargetTime();
        if (t.Current()) task->mTarget.Set(units+2);
        if (t.Failed()) task->mResult=EPlatoonResult(2);
        if (t.Phase()==1) task->mRoute={Vec(attackPath::middle),task->mGoal};
    }
    bool Step(int j) {
        if (j==1 && t.Killed()) units[2].mVariable.mUnknown115=true;
        auto r=task->Execute();
        Value(r);Value(task->mPhase);Value(task->mResult);Show(task->mGoal);Show(task->mPrevious);
        Value(task->mMoving);Value(Bits(task->mTravelTime));Value(Bits(task->mMergeTime));Value(Bits(task->mTargetTime));
        auto* target=task->mTarget.Get();
        Value(target?target->mConstant.mEntity.value:0);
        Value(task->mRoute.size());
        for (auto v:task->mRoute) Show(v);
        TraceCommands();
        return r>=0 && !Lift(task);
    }
};
} // namespace classic
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    {
        Moho::PlatoonLandAttackTask blank;
        blank.mPhase=7;blank.mResult=Moho::EPlatoonResult(2);blank.mMoving=true;
        blank.mTravelTime=1.5f;blank.mMergeTime=7.f;blank.mTargetTime=2.5f;
        blank.Reset();
        classic::Check(!blank.mPhase && !blank.mResult && !blank.mMoving && blank.mTravelTime==0 &&
                       blank.mMergeTime==7.f && blank.mTargetTime==2.5f);
        classic::Check(!blank.mThread && !blank.mTarget.Get() && blank.mRoute.empty());
    }
    return classic::Cases<classic::Land>(argc>1?std::atoi(argv[1]):540,2);
}
