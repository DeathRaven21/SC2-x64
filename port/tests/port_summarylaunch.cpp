#include "CampaignMenu.h"
#include "CampaignSummary.h"
#include "GameSessionManager.h"
#include "summarylaunch_fixture.h"

namespace summarylaunch {
using namespace Moho;
struct SessionProbe : GameSessionManager {
    Case trial{};
    bool UpdateGame(const GSMGameData& data) override {
        Submit(data,LocalPlayer().mUnknown10);
        return true;
    }
    void Submit(const GSMGameData& data,U owner) {
        campaignlaunch::Game(owner,data.mUnknown84.c_str(),data.mUnknown48.c_str(),data.mUnknown64.c_str(),
            data.mUnknownBC,data.mUnknownD0,data.mUnknownDC,data.mUnknown40,data.mUnknown24,
            data.mUnknownD1,data.mUnknownD4,data.mUnknownDD,data.mUnknown14,
            data.mUnknown158,data.mUnknown15C,data.mUnknown28);
    }
    bool Launch(bool force) override {
        campaignlaunch::Start(force);
        return trial.Start();
    }
    using GameSessionManager::Launch;
};

struct Native {
    SessionProbe manager;
    ui::Scene scene;
    ui::SceneActions actions;
    CampaignHost mission;
    CampaignSummaryHost host;
    CampaignSummary summary{host};
    bool current=false,navigation=true,playing=false;
    Native() {
        scene.visible=false;
        host.mission=&mission;
        host.actions=&actions;
        host.load=[this](const char*,const char*) { return &scene; };
        host.transitions.hide=[](ui::Scene&) { Hide(); };
        host.navigation=&navigation;
        host.gameplayInput=[this](bool value) { playing=value; };
        host.focus=[this](ui::Element* node) { Check(!node);Focus(scene.visible,navigation,playing); };
        mission.currentSession=[this](auto* s) { return current && s==&manager; };
        mission.closeSession=[this](auto& s,bool force) {
            Check(&s==&manager && current);
            Close(force);current=false;
        };
        mission.game.openSession=[this](const char* name,const char* path) {
            campaignlaunch::Open(name,path);
            current=manager.trial.Open();
            return current?&manager:nullptr;
        };
        mission.game.elapsedTicks=[this] { campaignlaunch::Clock();return manager.trial.Seed(); };
        mission.game.submitPlayer=[](auto&,const auto&,U) { Check(false); };
    }
    bool Test(Case t) {
        manager.trial=t;
        GSMGameData game;
        game.mUnknown28=t.i^3121;
        game.mUnknown40=321;
        game.mUnknownD1=true;
        GSMPlayerData player;
        player.mUnknown10=t.Owner();
        manager.Host(game,player);
        current=t.Valid();
        mission.session=t.Manager()?&manager:nullptr;
        mission.game.submitGame={};mission.game.start={};
        if (t.i&2) mission.game.submitGame=[this](auto& s,const GSMGameData& g,U id) {
            Check(&s==&manager);manager.Submit(g,id);
        };
        if (t.i&4) mission.game.start=[this](auto& s,bool force) {
            Check(&s==&manager);return manager.Launch(force);
        };
        host.controller=t.i&1;
        Check(summary.Initialize());
        summary.difficulty=t.Difficulty();
        summary.noNis=t.NoNis();
        summary.active=true;
        scene.visible=t.i&8;
        scene.active=t.i&16;
        navigation=true;playing=false;
        bool result=summary.LaunchNext(t.Operation());
        Check(!summary.active && !scene.visible);
        Session(current,mission.session!=nullptr);
        summary.Shutdown();
        return result;
    }
};
} // namespace summarylaunch

int main(int argc,char** argv) { return campaignlaunch::Run<summarylaunch::Native>(argc,argv); }
