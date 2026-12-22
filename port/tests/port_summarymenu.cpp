#include "CampaignSummary.h"
#include "SessionExit.h"
#include "UserPrefs.h"
#include "summarymenu_fixture.h"

namespace summarymenu {
using namespace Moho;
struct Native {
    LuaInitGroups groups;
    ScriptState vm;
    CUserPrefs prefs;
    SessionPhase phase;
    std::unique_ptr<SessionExit> exit;
    ui::SceneActions actions;
    ui::Scene scene;
    ui::Element controls[3];
    CampaignSummaryHost h;
    bool navigation=false,input=true;
    Trial trial{};
    std::unique_ptr<CampaignSummary> menu;
    Native() {
        for (U i=0;i<3;++i) {
            controls[i].name=elements[i];
            scene.AddLayer(controls[i]);
        }
        h.load=[this](const char* alias,const char* name) { Loaded(alias,name);return &scene; };
        h.remove=Removed;
        h.transitions.hide=[](ui::Scene&) { std::printf(" hide"); };
        h.transitions.show=[](ui::Scene&) { std::printf(" show"); };
        h.actions=&actions;
        h.focus=[this](ui::Element* p) { Check(p==controls);std::printf(" focus"); };
        h.navigation=&navigation;
        h.gameplayInput=[this](bool on) { input=on; };
        h.beforeShow=[] { std::printf(" before"); };
        h.captureInput=[] { std::printf(" capture"); };
        h.endPrompt=[this] { if (trial.Prompt()) std::printf(" prompt"); };
        h.pause=[this] { if (!trial.Paused()) std::printf(" pause"); };
        h.stopMotors=[](float timer) { Check(timer==2.f);std::printf(" stop"); };
        prefs.save=[](const CUserPrefs&) { std::printf(" save"); };
        h.afterSave=[] { std::printf(" after"); };
        h.phase=&phase;
        h.capture=[] { std::printf(" profile"); };
        h.refresh=[] { std::printf(" refresh"); };
        h.refreshObjectives=[this] { Draw(menu->scroll); };
        h.objectiveCount=[this] { return trial.Count(); };
        h.nextOperation=[this](std::string& text) {
            std::printf(" next"); text=nextMap;return trial.Next();
        };
        h.launch=[](const std::string& text) { Check(text==nextMap);std::printf(" launch"); };
    }
    void Start(Trial t) {
        trial=t;
        input=true;navigation=false;
        phase={t.Phase(),t.Restart(),false};
        exit=std::make_unique<SessionExit>(phase);
        h.exit=exit.get();
        h.controller=t.Pad();
        prefs.SetLocation("",t.Saved()?"memory":"");
        h.prefs=t.Profile()?&prefs:nullptr;
        scene.visible=t.Visible(); scene.active=t.Active();
        for (auto& item:controls) item.visible=true;
        menu=std::make_unique<CampaignSummary>(h);
        Check(menu->difficulty==2 && !menu->noNis && !menu->active && !menu->scroll);
        menu->Register(groups);
        menu->Register(groups);
        auto* first=groups.user.First();
        Check(first && !first->Next() && !std::strcmp(first->Name(),command) &&
              !std::strcmp(first->Help(),help) && !std::strcmp(first->Category(),"<global>"));
        if (t.i&2) menu->Register(vm.Get());
        else groups.user.Apply(vm.Get());
        menu->scroll=32;
        Check(menu->Initialize() && !menu->scroll && !scene.visible && actions.Size()==(t.Pad()?2u:5u));
        menu->operation=nextMap;
        menu->scroll=t.Scroll();
    }
    void Status() {
        State(menu->active,scene.visible,controls[1].visible,controls[2].visible,navigation,input);
    }
    void Show(Trial t) {
        if (t.i%4==1) Check(!vm.Run("assert(UIShowCampaignSummary(123)==123)","@summary"));
        else if (t.i%4==3) Check(!vm.Run("UIShowCampaignSummary()","@summary"));
        else menu->Show();
        Status();
    }
    void Event(Trial t,U which,U j) {
        MauiEvent e;
        e.keyCode=int(t.Key(j));
        e.type=EMauiEventType(t.Type(j));
        e.sampleY=std::int16_t(t.Sample(j));
        e.button=EMauiJoystickButton(t.Button(j));
        bool result=actions.Dispatch(controls[2],e,names[which],j%2?"":"long unused action argument");
        Result(result,phase.phase,phase.pendingExit,exit->Pending(),menu->scroll);
        Status();
    }
    void Stop(Trial) {
        menu->Activate(false); Status();
        menu->Shutdown();
        Check(!actions.Size() && menu->operation.empty() && !menu->scene);
        menu.reset(); Check(!groups.user.First());
    }
};
} // namespace summarymenu

int main(int argc,char** argv) { return summarymenu::Run<summarymenu::Native>(argc,argv); }
