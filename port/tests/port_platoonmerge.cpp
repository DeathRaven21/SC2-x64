#include "cmdr_native.h"
#include "platoon_merge_fixture.h"

namespace mergeTest {
struct Driver : cmdr::Native {
    AiSkirmishTeamManager team;
    AiSkirmishStrategicManager other{game.other,sim,plan};
    CPlatoon group[4];
    explicit Driver(Data d) : cmdr::Native(cmdr::Scenario{4}) {
        sim.mArmies={nullptr,&game.enemy,&game.army};
        game.enemy.mConstant.mIndex=1;
        game.other.mCommandSpending=&other;
        game.other.mTaskStages[5]=&stage;
        game.enemy.mVariable.mUnknown160=d.Disabled(1);
        game.army.mVariable.mUnknown160=d.Disabled(2);
        strategy.mDifficulty=int(d.Difficulty(2));other.mDifficulty=int(d.Difficulty(1));
        team.mLeader=d.Leader();team.mArmies={d.Reverse()?1u:2u,d.Reverse()?2u:1u};
        platoon.mFlag12F=true;platoon.mController->mType=ESKIRMISHPLATOONTASK_NeuralAirAttack;
        game.army.mPlatoons.push_back(&platoon);
        for (U i=1;i<N;++i) {
            auto& g=group[i-1];
            auto& army=i%2?game.enemy:game.army;
            g.mSim=&sim;g.mArmy=&army;
            g.mController=std::make_unique<RootPlatoonTask>(g);
            g.mController->mType=ESkirmishPlatoonTaskType(d.Plan(i));
            units[i].mArmy=&army;units[i].mVariable.mUnknown115=false;
            units[i].mVariable.mTransform28.position=cmdr::Vec(d.Position(i));
            g.Assign(units[i],SQUADCLASS_Attack);
            g.mFlag12F=d.Enabled(i);
            army.mPlatoons.push_back(&g);
        }
    }
    ~Driver() {
        game.army.mPlatoons.clear();game.enemy.mPlatoons.clear();
    }
    void Query(Point p,float radius,U type) {
        auto plan=ESkirmishPlatoonTaskType(type);
        for (auto* found:{game.army.FindMergePlatoon(cmdr::Vec(p),radius,platoon,plan),
                         team.FindMergePlatoon(game.army,cmdr::Vec(p),radius,platoon,plan)})
            Value(found?U(found-group)+1:0);
    }
};
} // namespace mergeTest
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return mergeTest::Cases<mergeTest::Driver>(argc>1?std::atoi(argv[1]):512);
}
