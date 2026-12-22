#include "platoon_order_host.h"
#include "platoon_combat_fixture.h"

namespace combatorder {
using namespace Moho;
struct Driver : Native {
    explicit Driver(Scenario s) : Native(s.Seed()) {
        for (int i=0;i<s.Size();++i) {
            auto& u=units[i];
            u.mVariable.mUnknown115=s.Dead(i);
            u.mUnitVariable.mMovement=RULEUMT_Air;
            auto& a=u.GetAttributes();
            a.mCommandCaps=ERuleBPUnitCommandCaps(s.Allows(i)?-1:0);
            a.mValues[27]=a.mValues[28]=s.Range(i);
            platoon.Assign(u,ESquadClass(s.Squad(i)));
        }
        units[N-1].mArmy=&game.enemy;
    }
    void Issue(int op,Point& p,Scenario s) {
        gpg::Vector3 goal{p.x,p.y,p.z};
        CUnitCommandList result;
        auto kind=ESquadClass(s.Kind());
        auto& target=units[N-1];
        switch (op) {
        case 0: PatrolPlatoon(platoon,goal); break;
        case 1: result=AggressiveMovePlatoon(platoon,goal); break;
        case 2: result=AttackPlatoon(platoon,target,s.Clear(),kind); break;
        case 3: result=AttackPlatoon(platoon,target,kind); break;
        case 4: result=TeleportPlatoon(platoon,goal,kind); break;
        case 5: result=JumpPlatoon(platoon,goal); break;
        case 7: result=MovePlatoonToTarget(platoon,target,s.Clear(),kind); break;
        case 8: result=GuardPlatoon(platoon,target,kind); break;
        case 9: result=GuardPlatoon(platoon,goal,kind); break;
        case 6:
            platoon.mFlag12E=true;
            IssuePlatoonSelfDestruct(platoon,kind);
            Value(platoon.mFlag12E);
            for (auto& actor:units) Value(actor.mPlatoon==&platoon);
            break;
        }
        Value(result.size());
        for (auto& weak:result) Value(weak.Get()->mConstant.mId);
        for (auto& q:queues) Value(q.mType);
        p.y=goal.y;
    }
};
} // namespace combatorder
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return combatorder::Cases<combatorder::Driver>(argc>1?std::atoi(argv[1]):1792);
}
