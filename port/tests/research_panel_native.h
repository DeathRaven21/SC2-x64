#pragma once
#include "researchpanel_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/ResearchPanel.h"
#include "../src/moho/UserResearch.h"
extern "C" {
#include "lua.h"
}

namespace researchpanel {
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
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    ResearchPanel panel{ui.Get(),orders};
    explicit Native(const Plan& p):db(p.source),player(p.source) {
        auto* local=manager.AddLocal("player",0,42,p.sender);
        if (!p.sources) local->mValidCommandSources.ResetStorage();
        if (p.sources==2) local->mValidCommandSources.Add(p.sender+1);
        player.clients=&manager;
        player.armies={&army,&army};
        army.mConstant.mIndex=p.army;
        for (U i=0;i<3;++i) {
            auto& state=army.mResearch[p.tech+i];
            state.name=names[i];
            state.flags=p.Flags(i);
            state.count=p.Count(i);
            state.completed=p.Completed(i);
            state.costs.resize(state.count);
        }
        army.mVariable.mEconomy.mValues[0].mResearch=float(p.points)+.75f;
        driver.mBeat=p.beat;
        driver.mPendingSince=1;
        orders.player=&player;
        view.army=p.focus;
        view.lua=ui.Get();
        view.session=&driver;
        Run(init);
        panel.Load();
        auto entries=panel.Nodes("UEF_LAND");
        if (entries.size()!=3 || !panel.Nodes("missing").empty()) std::abort();
        for (auto& entry:entries) {
            if (entry.Left(panel.Grid())!=(entry.column-1)*56+4 ||
                entry.Top(panel.Grid())!=(entry.row-1)*46+4) std::abort();
        }
    }
    bool Attempt(U index) { return panel.TryResearch(names[index]); }
    void Run(const char* script) {
        if (ui.Run(script,"@army")) {
            std::fprintf(stderr,"%s: %s\n",script,lua_tostring(ui.Get(),-1));
            std::abort();
        }
    }
    void Read() {
        Run("read()");
        lua_getglobal(ui.Get(),"result");
        std::printf("%s ",lua_tostring(ui.Get(),-1));
        lua_pop(ui.Get(),1);
        Show(panel.Available());
        for (auto& [id,state]:army.mResearch) {
            Show(panel.Cost(id));Show(panel.Unlocked(id));
            Show(state.flags);Show(state.count);
            Show(U(state.costs.size()));
            for (auto cost:state.costs) Show(cost);
        }
        auto& q=army.mResearchQueue.Commands();
        Show(U(q.size()));
        for (auto& x:q) {
            auto* c=x.Get();
            Show(c->mConstant.mId.value);Show(c->mConstant.mWord4);Show(c->mConstant.mWord8);
            Show(c->mVariable.mUnknown00);Show(c->mBeat);
        }
    }
};
} // namespace researchpanel
