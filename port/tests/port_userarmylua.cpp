#include "userarmylua_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/UserOrderLua.h"
#include "../src/moho/UserResearch.h"
extern "C" {
#include "lua.h"
}

namespace userarmylua {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(1,1,false) {}
        unsigned sent=0;
        void Broadcast(const CMessage& m) override { ++sent;Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db;
    ScriptState ui;
    UserArmyContext player;
    UserArmy army;
    UserResearchState& research;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    LuaInitGroups groups;
    UserOrderLuaBindings forms{groups,orders};
    explicit Native(const Plan& p):db(p.source),player(p.source),research(army.mResearch[p.tech]) {
        auto* local=manager.AddLocal("player",0,42,p.sender);
        if (!p.sources) local->mValidCommandSources.ResetStorage();
        if (p.sources==2) local->mValidCommandSources.Add(p.sender+1);
        player.clients=&manager;
        player.armies={&army,&army};
        army.mConstant.mIndex=p.army;
        army.mResearchSpent=100;
        research.flags=0x45;
        research.count=3;
        research.costs={101,203,301};
        driver.mBeat=p.beat;
        driver.mPendingSince=1;
        orders.player=&player;
        view.army=p.focus;
        view.lua=ui.Get();
        view.session=&driver;
        groups.user.Apply(ui.Get());
        Run("IssueArmyCommand('Unknown', 12) IssueResearchCommand(1, 0, 40)");
        if (manager.sent) std::abort();
    }
    void Run(const char* script) {
        if (ui.Run(script,"@army")) {
            std::fprintf(stderr,"%s: %s\n",script,lua_tostring(ui.Get(),-1));
            std::abort();
        }
    }
    void Read() {
        Show(army.mResearchSpent);
        Show(research.flags);Show(research.count);
        Show(U(research.costs.size()));
        for (auto cost:research.costs) Show(cost);
        auto& q=army.mResearchQueue.Commands();
        Show(U(q.size()));
        for (auto& x:q) {
            auto* c=x.Get();
            Show(c->mConstant.mId.value);Show(c->mConstant.mWord4);Show(c->mConstant.mWord8);
            Show(c->mVariable.mUnknown00);Show(c->mBeat);
        }
    }
};
} // namespace userarmylua

int main(int argc,char** argv) { return userarmylua::Run<userarmylua::Native>(argc,argv); }
