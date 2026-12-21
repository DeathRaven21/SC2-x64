#include "aicondthreat_host.h"
#include "aicondplan_fixture.h"
#include "../src/moho/AiSkirmishBaseState.h"

namespace aicondplan {
using namespace aibrain64;
struct Native : aicondthreat::Native {
    AiSkirmishBase other[3];
    AiSkirmishBase* bases[4]{other,&base,other+1,other+2};
    Native() {
        for (U i=0;i<4;++i) strategy.mBases[names[i]]=bases[i];
        strategy.mFlags={{"first",true},{"second",false},{"this-is-a-very-long-flag",true}};
    }
    void Configure(Plan p) {
        for (U i=0;i<4;++i) {
            auto& s=*bases[i]->mState;
            s.mActive=p.Active(i);
            s.mNeedEngineer=p.Engineer(i);
            s.mNaval=p.Naval(i);
            s.mMassPoints.resize(p.Deposits(i));
            s.mMassBuilt=p.Built(i);
            s.mMassAllied=p.Allied(i);
            bases[i]->mPosition=Position(Center(p.Cell(i)));
        }
        sim.mTick=p.Tick();
        strategy.mScoutPoints.resize(p.Bit(1));
        for (auto& point:strategy.mScoutPoints) {
            point.mRadar=p.Radar();
            point.mLOS=p.LOS();
        }
    }
    bool CheckRule(int kind,Plan p) {
        auto& spec=status.mSpec;
        status.mType=spec.mConditionType=ESkirmishConditionType(kind);
        spec.mConditionStringOne=p.Flag();
        spec.mConditionIntegerOne=p.Age();
        spec.mConditionBool=p.Bit(2);
        return status.Evaluate(brain,nullptr);
    }
    int Pick(bool defense) {
        auto* selected=defense ? strategy.BaseNeedingDefenses():strategy.BaseNeedingEngineer();
        if (!selected) return -1;
        for (int i=0;i<4;++i) if (selected==bases[i]) return i;
        std::abort();
    }
};
} // namespace aicondplan

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::SIM_RegisterEnums();
    return aicondplan::Cases<aicondplan::Native>(argc,argv);
}
