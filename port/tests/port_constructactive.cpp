#include "../src/moho/ConstructionController.h"
#include "../src/moho/HudMap.h"
#include "../src/moho/MauiControl.h"
#include "../src/moho/ObjectivePanel.h"
#include "../src/moho/ScriptState.h"
#include "constructactive_fixture.h"
extern "C" {
#include <lua.h>
}

namespace constructactive {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::Scene scene,hud,other;
    ui::Element items[Count],world;
    ui::ObjectiveController input;
    ui::HudMap map;
    ui::ConstructionHost host;
    ui::ConstructionController owner{host};
    bool allowed=true;
    std::unique_ptr<CMauiControl> mini;
    explicit Native(Trial t) {
        Check(!vm.Run(init,"@fixture"));
        auto* L=vm.Get();
        lua_getglobal(L,"screen");
        LuaObject screen(L,-1);
        lua_pop(L,1);
        mini=std::make_unique<CMauiControl>(screen);
        // The first attached Maui root can leave a nil reference on the stack.
        if (lua_gettop(L)==1 && lua_isnil(L,-1)) lua_pop(L,1);
        Check(!lua_gettop(L));
        map.scene=&hud;
        map.mini=mini.get();
        scene.visible=t.Visible();
        scene.active=other.active=t.Active();
        other.visible=t.Extra();
        for (unsigned i=0;i<Count;++i) {
            auto& c=items[i];
            c.name=names[i];
            c.visible=i!=Rotate || t.Rotation();
            if (i<Rotate) scene.AddLayer(c);
            else if (i==Rotate?t.WithRotate():t.Background()) hud.AddLayer(c);
        }
        if (t.Present()) owner.scene=&scene;
        if (t.Secondary()) input.secondary=&other;
        input.secondaryActive=t.Extra();
        input.gestures=Gesture;
        input.focus=[this](ui::Element* e) {
            Check(e==&items[Radial] || e==&world);
            Focus(e==&world?1:0);
        };
        host.controller=t.Pad();
        host.input=&input;
        host.hud=&map;
        host.world=&world;
        host.lua=L;
        host.selection=[this](bool value) { Selection(allowed,value); };
        host.allowInput=[this](bool value) { allowed=value; };
        host.transitions.hide=[this](ui::Scene& s) { Transition(&s==&scene?0:1,false); };
        host.transitions.show=[this](ui::Scene& s) { Transition(&s==&scene?0:1,true); };
    }
    void Map(bool show) {
        map.SetMaximized(show);
        std::printf(" m%u%u%u",unsigned(items[Maximized].visible),unsigned(items[Minimized].visible),
                    unsigned(map.Maximized()));
    }
    void Activate(bool show,bool hidden) {
        host.hidden=hidden;
        owner.Activate(show);
        Status(scene.visible,owner.active,other.visible,input.secondaryActive,input.secondaryAllowed,
               owner.restoreSecondary,owner.restoreRotation,map.RotateMode(),
               items[Repeat].visible,items[Pause].visible,allowed);
    }
    void Verify(unsigned n) {
        Check(!lua_gettop(vm.Get()) && !vm.Run("assert(resets=="+std::to_string(n)+")","@verify"));
    }
};
} // namespace constructactive

int main(int argc,char** argv) {
    return constructactive::Run<constructactive::Native>(argc,argv);
}
