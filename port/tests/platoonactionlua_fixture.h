#pragma once
#include "platoon_action_script.h"
#include "platoon_combat_fixture.h"

namespace platoonactions {
using namespace porder;
using combatorder::Scenario;
inline std::string Action(int op,Scenario s) {
    auto squad=ClassName(s.Kind());
    auto last=squad.empty() ? "":","+squad;
    std::string transports=(s.n%7==0 && squad.empty()) ? "":s.Clear() ? ",true":",false";
    std::string goal="{"+std::to_string(.25f+s.n%15)+",-30,"+std::to_string(.5f+(s.n*7)%15)+"}";
    switch (op) {
    case 0: return "p0:Stop("+squad+")";
    case 1: return "p0:AttackTarget(u4"+last+")";
    case 2: return "p0:MoveToTarget(u4"+transports+last+")";
    case 3: return "p0:MoveToLocation("+goal+transports+last+")";
    case 4: return "p0:AggressiveMoveToLocation("+goal+last+")";
    case 5: return "p0:GuardTarget(u4"+last+")";
    case 6: return "p0:Patrol("+goal+last+")";
    default:return "p0:Destroy("+squad+")";
    }
}
template<class D> int Cases(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]):1024;
    for (int i=0;i<count;++i) {
        Scenario s{i/8};
        D d(s);
        Value(i);
        d.script.Run(Action(i%8,s));
        d.Trace();
        d.Report();
        std::puts("");
    }
    return 0;
}
} // namespace platoonactions
