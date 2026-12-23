#include "../src/moho/HudController.h"
#include "../src/moho/SessionPhase.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/WorldViewFocus.h"
#include "../src/moho/GSMGameData.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudworld_fixture.h"

namespace hudworld {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Trial t;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime runtime{io,display};
    HudControllerHost host{runtime};
    HudController hud{host};
    Element items[3];
    Scene panel;
    explicit Native(Trial trial):t(trial) {
        Check(hud.layer.kind==Kind::Group && !hud.blocked && !hud.hover && hud.tip.empty());
        Check(hud.elapsed==-1 && !hud.tipsEnabled && !hud.loadingSave);
        hud.loadingSave=t.Loaded();
        Check(hud.loadingSave==t.Loaded());
        for (U i=0;i<t.Count();++i) panel.AddLayer(items[i]);
    }
    void CheckExit() {
        SessionPhase phase;
        phase.phase=int(t.Phase());
        phase.pendingExit=t.Pending();
        bool changed=t.Changed();
        host.phase=&phase;
        host.profileChanged=&changed;
        host.campaignSummaryVisible=t.CampaignSummary();
        host.multiplayerSummaryVisible=t.MultiplayerSummary();
        hud.GameChanged(GSMGameData{});
        hud.Exit(t.Reason());
        std::printf(" exit %u%u %u",changed,phase.pendingExit,U(phase.phase));
        host.phase=nullptr;
        host.profileChanged=nullptr;
    }
    void Start() {
        U i=0;
        for (auto* part:{&host.construction,&host.research,&host.scoreboard,&host.objectives,&host.menu}) {
            part->activate=[i](bool value) { Switch(i,value); };
            ++i;
        }
        hud.Start();
    }
    void Scenes() {
        WorldViewFocus focus;
        host.worldFocus=[this,&focus] { return t.Attached()?&focus:nullptr; };
        runtime.host.current=t.Current()?&items[t.Current()-1]:nullptr;
        auto* target=t.HasScene()?&panel:nullptr;
        hud.SceneHidden(target);
        std::printf(" focus %u",focus.refresh);
        focus.refresh=false;
        hud.SceneShown(target);
        std::printf(" %u",focus.refresh);
        runtime.host.current=nullptr;
        host.worldFocus={};
    }
    void Show(U index,bool button,bool enabled,bool tips) {
        auto& item=items[index];
        item.kind=button?Kind::Button:Kind::Toggle;
        item.enabled=enabled;
        hud.tipsEnabled=tips;
        bool result=hud.ShowTip(item,t.Key(index));
        U id=0;
        for (U i=0;i<3;++i) if (hud.hover==items+i) id=i+1;
        Tip(result,id,hud.tip.c_str(),hud.elapsed);
    }
};
} // namespace hudworld

int main(int argc,char** argv) {
    return hudworld::Run<hudworld::Native>(argc,argv);
}
