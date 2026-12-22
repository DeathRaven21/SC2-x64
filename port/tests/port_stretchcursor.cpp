#include "stretchcursor_fixture.h"
#include "StretchCursor.h"
#include "LuaTable.h"
#include "WorldViewPad.h"
#include "ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace stretchcursor {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::Element items[count];
    ui::Scene scene;
    ReticleHost host;
    Native() {
        host.lua=vm.Get();
        host.load=[this](const char* alias,const char* file) {
            Load(alias,file);
            return &scene;
        };
        host.remove=Remove;
        for (unsigned i=0;i<count;++i) {
            items[i].name=names[i];
            scene.AddLayer(items[i]);
        }
        Check(!vm.Run(prepare,"@reticle"));
    }
    void CheckTrial(Trial t) {
        UIReticleManager m(host);
        Check(!m.panel.enabled && !m.Visible() && !m.AreaMode() && !m.overlayTarget && !m.target.Get());
        Check(!m.ReticleSettings().State() && !m.Orders().State() && m.cursorId==0x80000000u);
        for (const auto& b:m.buttons) Check(!b.base && !b.a && !b.x && !b.y);
        host.controller=t.Pad();
        host.hidden=t.Hidden();
        scene.visible=t.Visible();
        scene.active=t.Active();
        m.panel.events.show=[this](ui::Scene& s) { Check(&scene==&s);events+='S'; };
        m.panel.events.hide=[this](ui::Scene& s) { Check(&scene==&s);events+='H'; };
        for (auto& e:items) e.visible=true;
        m.cursorId=m.mode=m.pointer=1;
        WorldViewPad::held=1;
        Check(!vm.Run(t.Init(),"@reticle"));
        Check(m.Initialize());
        Check(!vm.Run("assert(step==3)","@reticle") && !lua_gettop(host.lua));
        Check(!m.mode && !m.pointer && !m.AreaMode() && !WorldViewPad::held && m.cursorId==0x80000000u);
        Check(m.panel.scene==(t.Pad()?&scene:nullptr));
        ui::Element* found[]{m.stretch,m.buttonA,m.buttonX,m.buttonY,m.floatingY,m.icon,
            m.unselected,m.selected,m.attack,m.overlays[0],m.overlays[1],m.overlays[2],
            m.overlays[3],m.connector,m.pointers[0],m.pointers[1],m.pointers[2],m.pointers[3]};
        static_assert(std::size(found)==count);
        for (unsigned i=0;i<count;++i) {
            Check(found[i]==(t.Pad()?&items[i]:nullptr));
            Check(items[i].visible==(!t.Pad() || (i!=0 && i!=13)));
        }
        Check(LuaIsTable(m.ReticleSettings())==t.Pad() && LuaIsTable(m.Orders())==t.Pad());
        auto& p=m.paint;
        PrintSettings(p.selectColor,p.attackColor,
            {Bits(p.minRadius),Bits(p.maxRadius),Bits(p.minZoom),Bits(p.maxZoom),Bits(p.delay),
             Bits(m.floatOffset),Bits(m.upAlpha),Bits(m.downAlpha),Bits(m.disabledAlpha)});
        auto record=[&] { State(m.panel.enabled,scene.visible,m.Visible()); };
        record();
        m.panel.Show(t.Show());
        record();
        m.Enable(false);
        record();
        host.hidden=!t.Hidden();
        m.Enable(true);
        record();
        m.Shutdown();
        Check(!m.stretch && !m.panel.scene && !m.buttonA && !m.buttonX && !m.buttonY && !m.connector);
        record();
        Check(!lua_gettop(host.lua));
    }
};
} // namespace stretchcursor
int main(int argc,char** argv) { return stretchcursor::Run<stretchcursor::Native>(argc,argv); }
