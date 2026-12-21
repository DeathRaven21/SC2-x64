#include "classic_platoon.h"
#include "navalattack_fixture.h"
#include "../src/moho/PlatoonNavalAttack.h"

namespace classic {
struct Naval : Native {
    PlatoonNavalAttackTask* task;
    explicit Naval(Scenario s) : Native(s) {
        task=dynamic_cast<PlatoonNavalAttackTask*>(root.mThread->mTaskTop);
        Check(task);
        Value(Bits(task->mSearchRadius));Value(Bits(task->mMaxRange));
        SeaSearch h{t};
        task->mGoal=Vec(h.Goal());task->mPrevious=Vec(h.Previous());
        task->mPhase=h.Phase();task->mMoving=h.Moving();task->mCarrierTime=h.CarrierTime();
    }
    bool Step(int j) {
        if (j==1 && t.Killed()) units[2].mVariable.mUnknown115=true;
        Value(task->Execute());Value(task->mPhase);Show(task->mGoal);Show(task->mPrevious);
        Value(task->mMoving);Value(Bits(task->mCarrierTime));
        TraceCommands();
        return !CarrierBuild(task);
    }
};
} // namespace classic
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return classic::Cases<classic::Naval>(argc>1?std::atoi(argv[1]):720,5);
}
