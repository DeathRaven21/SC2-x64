#include "../src/moho/HudCommandAction.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UISceneAnimation.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/ClientManager.h"
#include "commandshortcut_fixture.h"
extern "C" {
#include <lua.h>
}

namespace shortcut {
using namespace Moho;
struct Native {
    ScriptState vm;
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{1};
    UserUnit units[3];
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    ui::HudCommandHost host;
    ui::HudCommandScene layout{host};
    ui::HudCommandAction action{layout,orders};
    WorldController pad;
    ui::Element e[11];
    ui::Scene panel;
    ui::SceneAnimations animations;
    Native() {
        auto* L=view.lua=vm.Get();
        Check(!vm.Run(script,"@commandshortcut"));
        lua_getglobal(L,"orders");
        layout.orders=LuaObject(L,-1);
        lua_pop(L,1);
        layout.commands=&panel;
        layout.panel.transitions.show=[](ui::Scene&){ Show(true); };
        layout.panel.transitions.hide=[](ui::Scene&){ Show(false); };
        for (int k=0;k<11;++k) {
            e[k].name=names[k];
            panel.AddLayer(e[k]);
        }
        auto a=std::make_unique<ui::SceneAnimation>();
        a->name="fade_out";
        a->rate=20;
        a->last=5;
        a->scene=&panel;
        animations.Insert(0,std::move(a));
        action.refresh=[this](ui::Element& item) { Refresh(unsigned(&item-e),item.enabled); };
        action.Bind(pad);
    }
    void Test(Trial t) {
        panel.active=t.Active();
        panel.visible=t.Visible();
        for (int k=0;k<11;++k) {
            e[k].visible=t.Shown(k);
            e[k].enabled=t.Enabled(k);
        }
        action.shortcutAnimations=t.Fade()?&animations:nullptr;
        auto& fade=*animations.items[0];
        fade.Stop();
        fade.finished={};
        fade.elapsed=1;
        view.selected.clear();
        for (U j=0;j<t.Selection();++j) {
            units[j].mId={100+j};
            units[j].mUnitVariable.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(t.Caps(j));
            view.selected.try_emplace(100+j,&units[j]);
        }
        e[8].style.text="previous";
        auto ready=pad.UseShortcut(t.Slot(),t.Order(),ERuleBPUnitCommandCaps(masks[t.Slot()]),
                                   orders.Selected());
        Check(!lua_gettop(view.lua));
        for (const auto& item:e) ElementState(item.visible,item.enabled);
        State(ready,panel.visible,e[8].style.text,bool(fade.finished));
        if (fade.finished) {
            Check(fade.state==ui::SceneAnimation::Forward && fade.elapsed==0);
            fade.Update(1.f);
        }
        ElementState(panel.visible,panel.active);
    }
};
} // namespace shortcut
int main(int argc,char** argv) {
    return shortcut::Run<shortcut::Native>(argc,argv);
}
