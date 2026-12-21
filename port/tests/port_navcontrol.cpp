#include "navcontrol.h"

namespace navcontrol {
struct Control : Native {
    using Native::Native;
    void Run(const Frame& t) {
        if (!t.air) {
            switch (t.op%4) {
            case 0:nav.AbortMove(t.mu);break;
            case 1:Log(nav.CheckArrival());break;
            case 2:Log(nav.MakeIdle());break;
            case 3:nav.NotifyReset();break;
            }
            return;
        }
        switch (t.op) {
        case 0:Log(nav.SetGoalXYZ(t.point,t.mu));break;
        case 1:Log(nav.SetGoalXZ({t.point.x,t.point.z},t.mu));break;
        case 2:case 3:case 4:Log(nav.SetGoal(area,t.mu));break;
        case 5:nav.Track(&target);break;
        case 6:nav.Track(nullptr);break;
        case 7:Log(nav.CheckArrival());break;
        case 8:Log(nav.UpdateGoal(t.point));break;
        case 9:nav.NotifyReset();break;
        case 10:Log(nav.MakeIdle());break;
        case 11:case 12:Log(air.Tick());break;
        default:nav.AbortMove(t.mu);break;
        }
    }
};
} // namespace navcontrol
int main(int argc,char** argv) {
    return navcontrol::Run<navcontrol::NativeEngine,navcontrol::Control>(argc,argv);
}
