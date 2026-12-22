#include "platoonlua_native.h"
#include "platoonquerylua_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/PlatoonQueryLua.h"
#include "../src/moho/SimConsole.h"

namespace platoonqueries {
using namespace Moho;
struct Native : platoonlua64::World<PlatoonQueryLuaBindings> {
    AiSkirmishBase base;
    AiSkirmishItem item;
    Native() : World(init) {
        aibrain64::Check(base.Attach(aibrain64::Global(game.L,"base")));
        p[0].mItem=&item;
    }
    ~Native() {
        game.self.mPersonality=nullptr;
        p[0].mItem=nullptr;
        p[0].mSkirmishBase=nullptr;
    }
    void Trial(U i) {
        SIM_RunOpponentAI(sim)=i%3!=1;
        game.army.mVariable.mFaction=Faction(i);
        game.self.mPersonality=i%4 ? &units[1]:nullptr;
        p[0].mSkirmishBase=i%7 ? &base:nullptr;
        base.mState->mName=Name(i);
        item.mName=Name(i+1);
        game.self.mCurrentPlan=Name(i+2);
        Run("sample("+std::to_string(i)+")");
        std::printf("[%s] %s\n",p[0].mAI.c_str(),Result().c_str());
    }
};
} // namespace platoonqueries
int main(int argc,char** argv) {
    return platoonqueries::Cases<platoonqueries::Native>(argc,argv);
}
