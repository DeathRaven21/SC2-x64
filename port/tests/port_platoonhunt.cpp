#include "classic_platoon.h"
#include "platoonhunt_fixture.h"
#include "../src/moho/PlatoonHunt.h"

namespace classic {
struct Hunt final : Native {
    PlatoonHuntTask* task;
    std::vector<std::unique_ptr<Army>> peers;
    explicit Hunt(Scenario s) : Native(s) {
        task=dynamic_cast<PlatoonHuntTask*>(root.mThread->mTaskTop);
        Check(task && t.Sea()==bool(dynamic_cast<PlatoonNavalHuntTask*>(task)));
        Search h{t};
        Value(Bits(task->mSearchRadius));
        task->mGoal=Vec(h.Goal());task->mPhase=h.Phase();task->mMoving=h.Moving();
        game.self.mCurrentEnemy=&game.enemy;
        game.enemy.SetStartPosition({h.Enemy().x,h.Enemy().z});
        sim.mArmies={&game.army,&game.enemy};
        for (U j=0;j<h.Count();++j) {
            auto v=h.Candidate(j);
            auto& other=*peers.emplace_back(std::make_unique<Army>(game.other,&sim));
            other.mConstant.mIndex=j+3;
            other.mVariable.mUnknown160=h.Out(j);
            other.SetStartPosition({v.x,v.z});
            sim.mArmies.push_back(&other);
            utility.mMarkers[MARKERTYPE_NavalArea].push_back({Vec(v),"Naval"});
        }
        game.other.mArmy=&game.enemy;
        blip.mConstant.mEntity.value=0x70000038;
        blip.mSim=&sim;blip.mVariable.mTransform28.position=Vec(h.Contact());
        blip.mPerArmy.resize(3);
        blip.mPerArmy[2].mFlags=h.Hidden()?64:0;
    }
    void Finish() {
        if (!t.kind && !t.n) {
            // The original samples an undefined position without a current enemy.
            auto count=db.mCommands.size();
            game.self.mCurrentEnemy=nullptr;
            task->mPhase=1;task->mMoving=false;
            Check(!task->Execute() && task->mPhase==2 && !task->mMoving);
            Check(db.mCommands.size()==count);
        }
        Native::Finish();
    }
    void Step() {
        Value(task->Execute());
        Value(task->mPhase);Value(task->mMoving);
        Show(task->mGoal);
        Value(rng.mTwister.mIndex);
        TraceCommands();
    }
};
} // namespace classic
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return classic::Hunts<classic::Hunt>(argc>1?std::atoi(argv[1]):1152);
}
