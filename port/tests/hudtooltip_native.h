#pragma once
#include "hudtooltip_fixture.h"
#include "HudTooltip.h"
#include "ConstructionTip.h"
#include "LanguageSettings.h"
#include "MauiEvent.h"
#include "ScriptState.h"
#include "UISceneBindings.h"
extern "C" {
#include <lua.h>
}

namespace hudtooltip {
using namespace Moho;
static lua_State* L;
static void AssignLayout(ui::Element& e,const Layout& r) {
    e.rect={int(r[0]),int(r[2]),int(r[1]),int(r[3])};
    e.mUnknown18=r[4];e.mUnknown1C=r[5];
    e.rotation=floats::FromBits(r[6]);
}
static Layout Read(const ui::ObjectiveTooltip::Placement& p) {
    auto& r=p.bounds;
    return {U(r.x0),U(r.x1),U(r.y0),U(r.y1),p.word18,p.word1c,Bits(p.rotation)};
}
static Layout Read(const ui::Element& e) {
    return Read({e.rect,e.mUnknown18,e.mUnknown1C,e.rotation});
}

struct Native {
    Trial t;
    ui::Element items[Count],anchor;
    ui::Scene scene;
    ui::SceneActions actions;
    ui::HudTooltipHost host;
    ui::HudTooltip tip{host};
    explicit Native(Trial t):t(t) {
        LanguageSettings::Get().SetWhitespaceWrap(t.Space());
        host.controller=t.Pad();
        host.lua=L;
        host.actions=&actions;
        host.measure=[](const ui::Element&,const char* text) { return listbox::Width(text); };
        host.load=[this](const char* alias,const char* path) { Open(alias,path);return &scene; };
        host.remove=Remove;
        host.transitions.show=[](ui::Scene&) { events+='S'; };
        host.transitions.hide=[](ui::Scene&) { events+='H'; };
        scene.visible=t.Visible();
        scene.active=t.Active();
        Check(!tip.requested && !tip.active);
        tip.opacity=.75f;
        for (U i=0;i<Count;++i) {
            auto& item=items[i];
            item.name=names[i];
            AssignLayout(item,t.Rect(i));
            scene.AddLayer(item);
        }
        AssignLayout(anchor,t.Rect(Count));
        items[Text].style.wrap=t.Wrap();
        items[Text].SetParent(items+Simple);
        items[Button].SetParent(items+Close);
    }
    void OpenTip() {
        Check(tip.Initialize());
        Check(actions.Size()==U(!t.Pad()) && tip.scene==(t.Pad()?nullptr:&scene));
        if (t.Pad()) return;
        Check(Read(tip.background)==t.Rect(Background) && Read(tip.large)==t.Rect(Large));
        Check(Read(tip.build)==t.Rect(Build) && Read(tip.simple)==t.Rect(Simple));
        Check(Read(tip.close)==t.Rect(Button));
        Check(tip.closeGroup==items+Close && tip.closeButton==items+Button);
    }
    void StateOf() {
        U mask=0;
        for (U i=0;i<Count;++i) mask|=U(items[i].visible)<<i;
        State(scene.visible,tip.requested,tip.active,tip.BuildVisible(),mask,Bits(tip.fade),Bits(tip.opacity));
    }
    void Show(bool state,bool hidden) { host.hidden=hidden;tip.Show(state); }
    void Update(float amount) { tip.Update(amount); }
    void Use(Slot mode) {
        if (mode==Large) tip.UseLarge();
        if (mode==Background) tip.UseBackground();
        if (mode==Simple) tip.UseSimple();
        Check(tip.group==items+mode && tip.label==items+(mode==Large?Detail:mode==Simple?Text:Caption));
    }
    void Assign(const std::string& text) { tip.SetText(text); }
    void Fit() { tip.Fit(); }
    void Move(int x,int y) { tip.Move(anchor,x,y);Check(tip.group->skipHit); }
    void Dump() {
        StateOf();
        Bounds(Read(tip.current));Bounds(Read(tip.Bounds()));
        Bounds(Read(items[Button]));Bounds(Read(items[Text]));
    }
    void Construction() {
        ui::ConstructionTip data;
        data.title="local_test";
        data.role="local_description of a unit";
        data.time="local_00:04";
        data.mass="193";data.energy="43";
        data.shortMass=t.i&16;data.shortEnergy=t.i&32;
        tip.SetBuild(data,t.Color());
        Check(tip.group==items+Build);
        for (U i=0;i<8;++i) Check(tip.costs[i]==items+Title+i);
    }
    void Costs() {
        for (auto i:{Text,Title,Role,Mass,Energy,Time}) {
            auto& style=items[i].style;
            Cost(style.text,i==Mass || i==Energy?style.color:0);
        }
    }
    void CloseTip() {
        if (t.Pad()) Check(tip.CloseRequest());
        else Check(actions.Dispatch(items[Button],MauiEvent{},"CloseRequest","closing a strategic panel"));
    }
    void Shutdown() { tip.Shutdown();Check(!tip.scene && !actions.Size()); }
};
inline void Prepare(Moho::ScriptState& vm) {
    hudtooltip::L=vm.Get();
    hudtooltip::Check(!vm.Run(hudtooltip::localization,"@hudtooltip"));
}
} // namespace hudtooltip
