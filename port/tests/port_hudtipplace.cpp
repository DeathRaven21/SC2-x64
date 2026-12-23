#include "hudtooltip_native.h"
#include "../src/moho/HudController.h"
#include "../src/moho/HudTooltipSettings.h"
#include "../src/moho/UISceneConsole.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudtipplace_fixture.h"

int main(int argc,char** argv) {
    using namespace hudtipplace;
    using namespace Moho;
    ScriptState vm;
    hudtooltip::Prepare(vm);
    uiscene::Memory io;
    ui::SceneDisplay display;
    ui::SceneRuntime runtime(io,display);
    return Cases(argc,argv,[&](Trial t) {
        hudtooltip::Native obj(t.Base());
        obj.OpenTip();
        U windows=0;
        ui::HudControllerHost host(runtime);
        host.user=vm.Get();
        host.tooltip=&obj.tip;
        host.windowSize=[&] { ++windows;return std::pair{t.Width(),t.Height()}; };
        ui::HudController hud(host);
        auto& anchor=obj.anchor;
        hudtooltip::AssignLayout(anchor,t.Anchor());
        anchor.kind=ui::Kind::Button;
        ui::HudTooltipSettings::renderOffset=t.Offset();
        ui::HudTooltipSettings::screenCheck=t.Edge();
        hud.tipsEnabled=true;
        obj.host.hidden=t.Hidden();
        if (t.Pending()) Check(hud.ShowTip(anchor,t.Name()));
        hud.tipsEnabled=t.Enabled();
        hud.RenderTip();
        State(hud.hover!=nullptr,Bits(hud.elapsed),windows,obj.items[hudtooltip::Text].style.text.c_str());
        if (t.Pending() && t.Enabled()) obj.Dump();
        obj.Update(.375f);
        Check(hud.HideTip());
        Check(!hud.hover && hud.elapsed==-1);
        obj.StateOf();
        obj.Shutdown();
    });
}
