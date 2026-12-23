#include "mpsummary_fixture.h"
#include "../src/moho/MultiplayerSummary.h"
#include "../src/moho/FrontendHosting.h"
#include "../src/moho/SCGameSessionServices.h"

namespace mpsummary {
using namespace Moho;
struct Native {
    Trial t;
    ui::Scene scene,other;
    ui::Element widgets[Count];
    MultiplayerSummaryHost host;
    SCGameSessionServices services;
    MultiplayerSummary menu{host};
    explicit Native(Trial trial):t(trial) {
        scene.visible=t.Visible();
        scene.active=t.Active();
        for (int j=0;j<Count;++j) {
            auto& e=widgets[j];
            e.name=names[j];
            e.visible=t.Shown(j);
            scene.AddLayer(e);
        }
        host.controller=t.Controller();
        host.replay=t.Replay()?&other:nullptr;
        host.services=&services;
        host.events=std::make_shared<FrontendSummaryState>();
        host.load=[this](const char* name,const char* file) { mainmenu::Load(name,file);return &scene; };
        host.bind=[](const char* key,SummaryAction action) { mainmenu::Add(key,U(action)); };
        host.unbind=mainmenu::Drop;
        host.remove=mainmenu::Remove;
        host.raise=[this](ui::Scene* p) { Check(p==host.replay);Raise(p!=nullptr); };
        host.transitions.hide=[](ui::Scene&) { mainmenu::Transition(false); };
        host.setText=[](ui::Element& e,const std::string& text) { Label(e.name.c_str(),text); };
        host.showSummary=Publish;
        host.rating=[this](SteamRatingReport& result) {
            Report();
            if (!t.Available()) return false;
            auto scores=t.Scores();
            result={scores[0],scores[1],scores[2],scores[3],t.Won(),t.Disconnected()};
            return true;
        };
        auto& p=menu.player;
        Check(!menu.Current() && !p.slot && p.name.empty() && !p.field20 && !p.color);
        Check(p.army==-1 && p.score==-1.f && p.faction.empty() && p.flag.empty());
        Start(menu.Platform().c_str(),p.team,
              U(p.detail[0].size()+p.detail[1].size()+p.detail[2].size()+menu.categories.size()));
    }
    void Initialize() {
        menu.Initialize();
        Check(menu.Current()==&scene && services.summary==&scene);
        if (host.controller) for (U j=0;j<4;++j) {
            menu.current=j;
            Check(menu.SelectedGroup()==&widgets[Player1+j]);
        }
        for (auto& [key,category]:menu.categories) Key(key.c_str(),unsigned(category));
        Start(menu.Platform().c_str(),int(menu.first),menu.limit);
        State(scene.visible,menu.Visible(),Mask());
    }
    U Mask() {
        U bits=0;
        for (int j=0;j<Count;++j) bits|=U(widgets[j].visible)<<j;
        return bits;
    }
    void Step(bool active,bool pending) {
        services.summaryVisible=active;
        host.events->pending=pending;
        menu.localWon=t.LeftSide();
        menu.Update();
        State(menu.Visible(),host.events->pending,Mask());
    }
    void Shutdown() {
        menu.Shutdown();
        Check(!menu.Current() && !menu.Visible() && !services.summary);
    }
};
} // namespace mpsummary
int main(int argc,char** argv) { return mpsummary::Run<mpsummary::Native>(argc,argv); }
