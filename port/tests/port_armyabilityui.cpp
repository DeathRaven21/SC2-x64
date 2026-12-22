#include "armyabilityui_fixture.h"
#include "AbilityBlueprint.h"
#include "ClientManager.h"
#include "GameRules.h"
#include "ResearchPanel.h"
#include "ScriptState.h"
#include "UserFrame.h"
extern "C" {
#include "lua.h"
}

namespace abilityui {
using namespace Moho;
struct Native {
    struct Rules final : RRuleGameRules {
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};
    std::unique_ptr<RAbilityBlueprint> defs[5];
    std::unique_ptr<UserFrameReceiver> receiver;
    ScriptState script;
    ResearchPanel panel{script.Get(),orders};

    Native() {
        for (U j=0;j<5;++j) defs[j]=std::make_unique<RAbilityBlueprint>(blueprints[j],&rules);
        orders.rules=&rules;
        receiver=std::make_unique<UserFrameReceiver>(orders,128,128);
    }
    void Test(const Trial& q) {
        SimFrame frame;
        frame.mTick=q.tick;
        frame.mFocusArmy=q.focus;
        frame.mBeat=q.index;
        if (!q.index) {
            frame.mNewArmies.resize(1);
            frame.mResearchDefinitions.resize(1);
        }
        auto& list=frame.mUpdates.mArmies.emplace_back().mAbilities;
        list.resize(q.count);
        for (U j=0;j<q.count;++j) {
            auto& info=list[j];
            info.mName=names[j];
            info.mBlueprint=defs[j].get();
            info.mActivationTick=q.Activation(j);
            info.mCooldownTick=q.Cooldown(j);
            info.mState=EAbilityStateType((q.index+j)%4);
            info.mEnabled=(q.index+j)&1;
            info.mRemainingUses=q.Uses(j);
            info.mMaxUses=q.Limit(j);
            defs[j]->mCommandType=EAbilityCommandType((q.index+j)%3);
            defs[j]->mActivationRetriggerDelay=q.Delay(j);
            defs[j]->mCooldown=q.Wait(j);
        }
        receiver->Apply(frame);
        Check(!script.Run(probe,"@ability"));
        lua_getglobal(script.Get(),"result");
        std::puts(lua_tostring(script.Get(),-1));
        lua_pop(script.Get(),1);
    }
};
} // namespace abilityui
int main(int argc,char** argv) { return abilityui::Run<abilityui::Native>(argc,argv); }
