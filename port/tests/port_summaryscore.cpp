#include "CampaignMenu.h"
#include "CampaignSummary.h"
#include "GameSessionManager.h"
#include "ScriptState.h"
#include "UserResearch.h"
#include "scenemovie_native.h"
#include "summaryscore_fixture.h"
extern "C" {
#include <lua.h>
}

namespace summaryscore {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::Scene scene;
    ui::SceneActions actions;
    ui::Element items[count];
    UserArmy army;
    GameSessionManager session;
    CampaignHost mission;
    CampaignSummaryHost host;
    CampaignSummary summary{host};
    int tick=0;
    float fraction=0;
    Native() {
        host.lua=vm.Get();
        host.load=[this](const char*,const char*) { return &scene; };
        host.actions=&actions;
        host.focusArmy=[this] { return &army; };
        host.clock={&tick,&fraction};
        host.text=Lookup;
        host.mission=&mission;
        host.refreshObjectives=Objectives;
        mission.session=&session;
        Check(!vm.Run(setup,"@summaryscore"));
    }
    void Test(Trial t) {
        auto* L=host.lua;
        Check(!vm.Run(t.Script(),"@case"));
        army.mVariable.mFaction=t.Faction();
        tick=t.Tick();fraction=t.Fraction();
        mission.currentSession=[t](auto*) { std::printf(" valid");return t.Valid(); };
        scene=ui::Scene{};
        for (int j=0;j<count;++j) {
            items[j]=ui::Element{};
            items[j].name=Name(j);
            if (t.Present(j)) scene.AddLayer(items[j]);
        }
        items[2].style.movieLoop=t.Loop();
        scenemovie::Sample sample(t.i);
        MauiMovieHost movies{nullptr,[&] { return std::make_unique<scenemovie::Player>(sample); }};
        ui::SceneMovie preview(items[2],&movies);
        host.movie=[&](auto& item) { Check(&item==items+2);return &preview; };
        host.controller=t.Pad();
        Check(summary.Initialize());
        summary.operation=t.Operation();
        summary.difficulty=t.Level();
        summary.Refresh();
        for (int j=0;j<count;++j) {
            auto& item=items[j];
            Item(item.visible,(j>=7?item.style.textures[0]:item.style.text).c_str());
        }
        lua_getglobal(L,"trace");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        summary.Shutdown();
        host.movie={};
        Check(!lua_gettop(L));
    }
};
} // namespace summaryscore

int main(int argc,char** argv) { return summaryscore::Run<summaryscore::Native>(argc,argv); }
