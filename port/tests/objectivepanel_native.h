#pragma once
#include "objectivepanel_fixture.h"
#include "../src/moho/ObjectivePanel.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ObjectiveTiming.h"
extern "C" {
#include <lua.h>
}

namespace objectivepanel {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::Element controls[Count];
    ui::Scene screen,status,tip;
    ui::Element widgets[6];
    ui::ObjectiveTooltip tooltip;
    ui::ObjectiveHud hud;
    ui::ObjectivePanelHost host;
    ui::ObjectivePanel panel{hud,host};
    explicit Native(U i) {
        Check(!panel.PopupVisible() && !panel.DetailsVisible());
        screen.visible=i%3!=0;
        screen.active=i%5!=0;
        for (int k=0;k<Count;++k) {
            auto& e=controls[k];
            e.name=names[k];
            e.visible=(i+k)%4!=0;
            e.style.color=0xff001234u+U(k);
            (k==Status?status:screen).AddLayer(e);
        }
        host.lua=vm.Get();
        host.localize=Localize;
        host.load=[&](const char* alias,const char* file) {
            mainmenu::Load(alias,file);
            return !std::strcmp(alias,"objectives")?&screen:&status;
        };
        host.remove=mainmenu::Remove;
        host.bind=[](const char* name,ui::ObjectiveAction a) { mainmenu::Add(name,U(a)); };
        host.unbind=mainmenu::Drop;
        host.transitions.show=[](ui::Scene& s) { Check(s.visible);mainmenu::Transition(true); };
        host.transitions.hide=[](ui::Scene& s) { Check(!s.visible);mainmenu::Transition(false); };
        for (int k=0;k<6;++k) {
            auto& e=widgets[k];
            e.name=tips[k];
            e.visible=(i+k)%3!=0;
            tip.AddLayer(e);
        }
        widgets[0].rect={int(i*41),int(i*41+22),int(i*41+11),int(i*41+33)};
        widgets[0].mUnknown18=i*41+44;
        widgets[0].mUnknown1C=i*41+55;
        U bits=i*41+66;
        std::memcpy(&widgets[0].rotation,&bits,4);
        tooltip.Load(tip);
        widgets[0].rect={};
        host.tooltip=&tooltip;
        host.setText=[&](ui::Element& e,const std::string& text) { Label(int(&e-controls),text); };
        host.setTexture=[&](ui::Element& e,const char* name) { Texture(int(&e-controls),name); };
        hud.Register(vm.Get());
        host.prepareTexture=[](const char* name) { Texture(Arrow,name); };
        ui::ObjectiveTiming::messageTime=Duration(i);
        ui::ObjectiveTiming::messageDelay=Delay(i);
        ui::ObjectiveTiming::blinkSpeed=Blink(i);
        Run(setup);
    }
    void Run(const std::string& code) { Check(!vm.Run(code.c_str(),"@fixture")); }
    void Initialize() {
        Check(panel.Initialize());
        U mask=0;
        for (int k=0;k<6;++k) mask|=U(widgets[k].visible)<<k;
        auto& p=tooltip.current;
        U words[]{U(p.bounds.x0),U(p.bounds.x1),U(p.bounds.y0),U(p.bounds.y1),p.word18,p.word1c,0};
        std::memcpy(words+6,&p.rotation,4);
        Tooltip(mask,tooltip.active,tooltip.group==widgets,tooltip.label==widgets+1,words);
    }
    void Tick(float dt,bool hidden,bool blocked) {
        host.hidden=hidden;
        host.blocked=blocked;
        panel.Tick(dt);
    }
    void Toggle() { panel.ToggleText(); }
    void Hide() { panel.HideDetail(); }
    void Dump() {
        std::array<U,2> mask{};
        for (int k=0;k<Count;++k) mask[k/32]|=U(controls[k].visible)<<(k%32);
        Controls(mask,panel.expanded);
        std::printf(" %u%u%u",U(panel.PopupVisible()),U(panel.ResearchVisible()),U(panel.DetailsVisible()));
        State(screen.visible,panel.active,controls[Status].visible,panel.count,
              U(hud.notifications.size()),hud.added,panel.selected,panel.remaining,panel.gap,panel.flash);
        for (int k=0;k<4;++k) {
            auto* p=panel.slots[k];
            int index=-1;
            for (unsigned i=0;i<hud.items.size();++i) if (hud.items[i].get()==p) index=int(i);
            Check(!p || index>=0);
            Slot(controls[Button+k].visible,controls[Image+k].style.color,index);
        }
        Check(!lua_gettop(vm.Get()));
    }
    void Stop() {
        panel.Shutdown();
        Check(!panel.PopupVisible() && !panel.ResearchVisible() && !panel.DetailsVisible());
        Check(!panel.scene && hud.items.empty() && !hud.refresh && !hud.completed);
    }
};
} // namespace objectivepanel
