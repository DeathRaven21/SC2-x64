#pragma once
#include "uidialog_fixture.h"
#include "../src/moho/UIDialog.h"

namespace uidialog {
using namespace Moho;
struct Native {
    Case t;
    DialogHost host;
    UIDialog dialog{host};
    ui::Scene panels[3];
    ui::Element nodes[3][43],world;
    ui::Element* focus=nullptr;
    int Id(ui::Element* p) const {
        if (!p) return -1;
        if (p==&world) return 2;
        return p==&nodes[0][0]?0:1;
    }
    explicit Native(Case trial):t(trial) {
        for (unsigned s=0;s<3;++s) {
            auto& scene=panels[s];
            scene.visible=t.Visible(s);
            scene.active=t.Active(s);
            for (unsigned n=s==2?35:0;n<(s==2?43:35);++n) {
                auto& node=nodes[s][n];
                node.name=Name(n);
                node.order=n;
                node.visible=t.Visible(n);
                if (t.Present(n)) scene.AddLayer(node);
                if (int parent=Parent(n);parent>=0) node.SetParent(&nodes[s][parent]);
            }
        }
        host.controller=t.Controller();
        host.blocked=t.Blocked();
        host.controllerBlocked=t.ControllerBlocked();
        host.load=[&](const char* name,const char* file){ return &panels[Alias(name,file)]; };
        host.bind=[](const char* name,DialogAction id){ Bind(name,unsigned(id)); };
        host.unbind=host.remove=Drop;
        host.play=Play;
        host.transitions.hide=[&](ui::Scene& scene){ std::printf(" hide%d",int(&scene-panels)); };
        host.transitions.show=[&](ui::Scene& scene){ std::printf(" show%d",int(&scene-panels)); };
        host.raise=[&](ui::Scene* scene){ std::printf(" top%d",int(scene-panels)); };
        focus=t.World()?&world:nullptr;
        host.worldView=&world;
        host.focused=[&]{ return focus; };
        host.focus=[&](ui::Element* p){ focus=p;std::printf(" focus%d",Id(focus)); };
        if (t.HasSession()) host.requestPause=[](bool show){ std::printf(" pause%d",int(show)); };
        if (t.Restore()) host.restoreWorld=[]{ std::printf(" restore"); };
    }
    void Initialize() { dialog.Initialize(); }
    void Shutdown() { dialog.Shutdown();Check(!dialog.Initialized()); }
    void Visible(bool show) { dialog.SetVisible(show); }
    void Wait(bool show) { dialog.SetWaiting(show); }
    void ShowText() { dialog.Show("text only"); }
    void Show() {
        DialogRequest req;
        req.text=message;
        for (unsigned n=0;n<3;++n) {
            req.labels[n]=t.Label(n);
            if (t.Callback(n)) req.callbacks[n]=[this,n] {
                Check(!dialog.IsOpen());
                std::printf(" press%u",n);
            };
        }
        req.tutorial=t.Tutorial();req.waiting=t.Wait();req.pause=t.Pause();
        dialog.Show(req);
    }
    void Press(unsigned n) { dialog.Press(n); }
    void Action() {
        MauiEvent event;
        event.type=EMauiEventType(t.Type());
        event.keyCode=t.Key();
        event.button=EMauiJoystickButton(t.Button());
        Check(!dialog.Dispatch(DialogAction(t.Action()),event));
    }
    void Update(float delta) {
        dialog.Update(delta);
        for (unsigned n=35;n<43;++n) std::printf("%c",Texture(nodes[2][n].style.textures[0]));
    }
    void Dump() const {
        State(dialog.IsOpen(),dialog.Initialized(),dialog.Step(),dialog.Remaining(),Id(focus));
        for (auto& panel:panels) std::printf("%d",int(panel.visible));
        for (unsigned s=0;s<2;++s)
            for (unsigned n=0;n<35;++n) Node(nodes[s][n].visible,nodes[s][n].style.text);
    }
};
} // namespace uidialog
