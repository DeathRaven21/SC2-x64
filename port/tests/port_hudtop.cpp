#include "../src/moho/HudTop.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/ObjectiveHud.h"
#include "../src/moho/UserPrefs.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/WorldViewTracking.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "mauicontrol_native.h"
#include "hudtop_fixture.h"

namespace hudtop {
using namespace Moho;
using namespace Moho::ui;
void Draw(const Element&,PrimBatcher&) {}
void Previous(const Element&,PrimBatcher&) {}
struct Native {
    maui64::State vm;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime runtime{io,display};
    Scene scene;
    Element items[Count];
    CameraImpl camera{640,480};
    CUserPrefs preferences;
    ObjectiveHud objectives;
    std::unique_ptr<CMauiControl> mini;
    HudControllerHost hud{runtime};
    HudTopHost host{hud};
    std::unique_ptr<HudTop> top;
    Trial plan{};
    bool removed=false;
    Native() {
        vm.Run("root={}");
        mini=std::make_unique<CMauiControl>(vm.Global("root"));
        host.objectives=&objectives;
        host.camera=&camera;
        host.tracking=&WorldViewTracking::Get();
        host.draw=Draw;
        host.load=[this](const char* alias,const char* name) {
            Check(std::string(alias)=="hud" && !std::strcmp(alias,name));
            Check(runtime.actions.Size()==2);
            return &scene;
        };
        host.remove=[this](const char* key) {
            Check(!std::strcmp(key,"hud") && !runtime.actions.Size());
            removed=true;
        };
        host.transitions.hide=[](Scene&){ Mark('V',0); };
        host.transitions.show=[](Scene&){ Mark('V',1); };
        hud.menu.activate=[](bool show){ Mark('M',show); };
        hud.research.activate=[](bool){ Mark('R',1); };
        host.exists=[this](const char* path){
            std::printf("file=%s ",path);
            return plan.HasMap();
        };
    }
    void Rect(bool update) {
        auto& rect=items[Map].rect;
        rect.x0=plan.Edge(0,update);rect.x1=plan.Edge(1,update);
        rect.y0=plan.Edge(2,update);rect.y1=plan.Edge(3,update);
    }
    void Begin(Trial t) {
        plan=t;removed=false;
        runtime.textures.ClearPending();
        scene=Scene{};
        scene.visible=t.Visible();scene.active=t.Active();
        for (U i=0;i<Count;++i) {
            auto& e=items[i];
            e.name=names[i];e.visible=true;
            if (t.Present(i)) scene.AddLayer(e);
        }
        items[Map].style.widget.SetDraw(Previous);
        items[Map].style.textures[0].clear();
        Rect(false);
        camera.SetOrthographic(false);mini->SetHidden(t.InitiallySmall());
        host.mapPath=t.Path();
        host.preferences=t.Config()?&preferences:nullptr;
        preferences.WriteInt("profile.current",t.Profile());
        preferences.WriteBool("profile.profiles["+std::to_string(t.Profile())+"].stratview",t.Maximized());
        hud.hidden=t.Hidden();hud.replayMode=t.Replay();hud.controller=t.Pad();
        objectives.added=t.Added();
        top=std::make_unique<HudTop>(host);
        Check(!top->Mini() && hud.top.requested);
        auto* view=t.Mini()?mini.get():nullptr;
        top->SetMini(view);Check(top->Mini()==view);
        if (t.n%2) top->Attach(scene);
        else Check(top->Initialize());
        Check(runtime.actions.Size()==(t.MapReady()?3:2));
        Check(hud.top.scene==&scene && hud.topLeft==items+Backdrop && hud.topRight==items+Info);
        Check(host.tracking->indicator==(t.MapReady() && t.Present(Tracking)?items+Tracking:nullptr));
    }
    void Resize() {
        Rect(true);
        display.Resize(1600,900);
    }
    bool Press(U id,U key) {
        MauiEvent event{};event.keyCode=int(key);
        return runtime.actions.Dispatch(items[0],event,actions[id],"a full-length action payload");
    }
    void Inspect() {
        U mask=0;
        for (U i=0;i<Count;++i) mask|=U(items[i].visible)<<i;
        int edges[4]{};
        if (plan.MapReady()) {
            edges[0]=int(mini->mLeft.Get());edges[1]=int(mini->mRight.Get());
            edges[2]=int(mini->mTop.Get());edges[3]=int(mini->mBottom.Get());
        }
        Result(scene.visible,hud.top.requested,top->ObjectiveAdded(),camera.IsOrthographic(),mini->IsHidden(),
               mask,items[Map].style.widget.GetDraw()==Draw,edges,items[Map].style.textures[0],runtime.textures.Names());
    }
    void End() {
        if (plan.n%3==0) top->Shutdown();
        top.reset();
        Check(!runtime.actions.Size() && !hud.top.scene && !hud.top.requested && !host.tracking->indicator);
        Check(removed==!(plan.n%2) && items[Map].style.widget.GetDraw()==Previous);
        display.Resize(800,600);
    }
};
} // namespace hudtop

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return hudtop::Run<hudtop::Native>(argc,argv);
}
