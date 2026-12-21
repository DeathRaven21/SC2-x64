#include "ai_brain_lua.h"
#include "aibasepick_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include <windows.h>

namespace aibasepick {
using namespace aibrain64;
struct Native : Host {
    Vm game{*this};
    CRandomStream rng;
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    AiSkirmishStrategicManager manager{game.self,sim,plan};

    Native() {
        game.Describe("StrategicManagerPickStartingBase","StrategicManagerPickStartingBase",true);
        game.Initialize(script);
        game.self.mCommandSpending=&manager;
        sim.mRandom=&rng;
        int index=rng.mTwister.mIndex;
        Check(!manager.PickStartingBase() && !manager.PickExpansionBase());
        Check(rng.mTwister.mIndex==index+2);
    }
    ~Native() { game.self.mCommandSpending=nullptr; }
    void Prepare(U i,U a,U b) {
        if (i%97==0) rng.mTwister.Seed(i*10061+47);
        plan.mStartingBases.assign(names,names+a);
        plan.mExpansionBases.clear();
        for (U j=0;j<b;++j) plan.mExpansionBases.emplace_back(names[Count-1-j]);
    }
    std::string Lua(U k) {
        Run(game.vm,"exercise("+std::to_string(k)+")");
        return Result(game.vm);
    }
    const char* Expansion() { return manager.PickExpansionBase(); }
    U Index() { return rng.mTwister.mIndex; }
};
} // namespace aibasepick

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aibasepick::Cases<aibasepick::Native>(argc,argv);
}
