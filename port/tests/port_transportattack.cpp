#include "classic_platoon.h"
#include "transportattack_fixture.h"
#include "../src/moho/PlatoonTransportAttack.h"

namespace classic {
struct TransportAttack : Native {
    PlatoonTransportAttackTask* task;
    Army other{game.other,&sim};
    explicit TransportAttack(Scenario s) : Native(s) {
        task=dynamic_cast<PlatoonTransportAttackTask*>(root.mThread->mTaskTop);
        Check(task);
        Value(Bits(task->mSearchRadius));
        LiftSearch h{t};
        task->mGoal=Vec(h.Goal());task->mPhase=h.Phase();task->mMoving=t.Moving();
        if (t.Failed()) task->mResult=EPlatoonResult(2);
        game.self.mCurrentEnemy=h.Enemy()?&game.enemy:nullptr;
        game.enemy.SetStartPosition({h.EnemyStart().x,h.EnemyStart().z});
        other.mConstant.mIndex=3;other.mVariable.mUnknown160=t.Row()%5==0;
        other.SetStartPosition({77,36});game.other.mArmy=&game.enemy;
        sim.mArmies={&game.army,&game.enemy,&other};
        rules.carriers.mHelper.mRules=&rules;
        if (h.HasStat())
            game.army.stats.GetFloatItem("Units_Active")->mByBlueprint[types[4].get()]=h.Count();
    }
    bool Step(int) {
        Value(task->Execute());
        Value(task->mPhase);Value(task->mResult);Value(task->mMoving);Show(task->mGoal);
        Value(rng.mTwister.mIndex);
        TraceCommands();
        return !Lift(task);
    }
};
} // namespace classic
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return classic::Cases<classic::TransportAttack>(argc>1?std::atoi(argv[1]):576,6);
}
