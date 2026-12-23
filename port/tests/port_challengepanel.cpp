#include "../src/moho/ChallengePanel.h"
#include "../src/moho/GSMBet.h"
#include "../src/moho/UISceneConsole.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "challengepanel_fixture.h"

namespace challengepanel {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Trial t;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime runtime{io,display};
    HudControllerHost hud{runtime};
    ChallengeHost host{hud};
    Element items[Count];
    Scene scene;
    GSMBet request;
    bool removed=false;
    std::unique_ptr<ChallengePanel> prompt;
    ChallengePanel::Prompt callback;
    explicit Native(Trial trial):t(trial) {}
    void Begin() {
        scene.active=t.Active();scene.visible=t.Visible();
        hud.controller=t.Controller();
        host.load=[this](const char* key,const char* name) {
            Check(!std::strcmp(key,"challenge") && !std::strcmp(key,name));return &scene;
        };
        host.remove=[this](const char* key){
            Check(!std::strcmp(key,"challenge") && !runtime.actions.Size());removed=true;
        };
        host.transitions.hide=[](Scene&){std::printf("-");};
        host.transitions.show=[](Scene&){std::printf("+");};
        host.pause=[](bool paused){std::printf("%c",paused?'P':'R');};
        host.respond=[](bool accept){std::printf("B%u",U(accept));};
        host.text=Localize;
        host.avatar=[this](Element& image,Id id){
            Check(&image==items+Avatar);
            std::printf("A%x_%x ",U(id>>32),U(id));return id&1;
        };
        request.state=4;request.rounds=t.Rounds();
        host.request=t.Session()?&request:nullptr;
        for (U i=0;i<Count;++i) {
            items[i].name=names[i];items[i].enabled=items[i].visible=true;
            scene.AddLayer(items[i]);
        }
        prompt=std::make_unique<ChallengePanel>(host);
        callback=prompt->Callback();
        if (t.Attach()) prompt->Attach(scene);
        else if (!t.Lazy()) Check(prompt->Initialize());
    }
    void Show(bool visible,const char* name,Id id) {
        callback(visible,name,std::int64_t(id));
        Check(runtime.actions.Size()==(t.Controller()?0u:2u));
        if (!t.Controller()) Check(hud.challenge.scene==&scene && prompt->Panel()==&scene);
    }
    void Report() {
        State(prompt->Open(),scene.visible,items[Accept].enabled,items[Reject].enabled,
              items[Avatar].visible,prompt->Remaining(),prompt->Delay(),items[Name].style.text,
              items[Current].style.text,items[Next].style.text,items[RejectLabel].style.text);
    }
    void Step(float seconds) { runtime.ticks.Update(seconds); }
    void Choose(bool yes) {
        MauiEvent event{};auto i=yes?0u:1u;
        Check(runtime.actions.Dispatch(items[i],event,actions[i],"matchmaking challenge"));
    }
    void Clear() { request.state=0; }
    void Reopen() { request.state=4;request.rounds=1; }
    void End() {
        prompt->Shutdown();
        Check(!runtime.actions.Size() && !prompt->Panel() && !prompt->Open() && !hud.challenge.scene);
        Check(removed==(!t.Controller() && !t.Attach()));
        callback(1,"retired",0);
        Check(!prompt->Panel() && !runtime.actions.Size());
        prompt.reset();
        callback(1,"expired",0);
        runtime.ticks.Update(42);
        Check(!runtime.actions.Size());
    }
};
} // namespace challengepanel

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        challengepanel::Trial t{unsigned(i)};
        challengepanel::Native test(t);challengepanel::Exercise(test,t);
    }
}
