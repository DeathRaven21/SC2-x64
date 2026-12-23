#include "HudController.h"
#include "HudTooltip.h"
#include "HudTooltipSettings.h"
#include "Localization.h"
#include "SessionPhase.h"
#include "UISceneConsole.h"
#include "WorldViewFocus.h"
#include <limits>

namespace Moho::ui {
HudController::HudController(HudControllerHost& owner):host(owner) {
    layer.kind=Kind::Group;
}

void HudController::Exit(int reason) {
    if (reason==4) {
        if (host.profileChanged) *host.profileChanged=true;
        if (!host.campaignSummaryVisible && !host.multiplayerSummaryVisible) return;
    }
    if (host.phase) host.phase->RequestExit();
}

void HudController::Start() {
    host.construction.Activate(false);
    host.research.Activate(false);
    host.scoreboard.Activate(false);
    host.objectives.Activate(false);
    host.menu.Activate(true);
}

bool HudController::ShowTip(Element& sender,const std::string& key) {
    // A live button has type 7 at +0x54, unlike the packed scene table
    // index. Only buttons consult the enabled byte at +0x9d.
    if (!tipsEnabled || (sender.kind==Kind::Button && !sender.enabled)) return false;
    hover=&sender;
    tip=key;
    elapsed=0;
    return true;
}

bool HudController::HideTip() {
    if (host.tooltip) host.tooltip->Show(false);
    elapsed=-1;
    hover=nullptr;
    return true;
}

void HudController::RenderTip() {
    elapsed=-1;
    if (!hover) return;
    if (!tipsEnabled) {
        hover=nullptr;
        return;
    }
    auto* tooltip=host.tooltip;
    if (!tooltip) return;
    tooltip->UseSimple();
    auto text=host.scenes.scripts.Text(tip.c_str(),"tooltips");
    tooltip->SetText(LOC(host.user,text.c_str()));
    tooltip->Fit();
    if (!tooltip->group || !hover) return;

    auto [width,height]=host.windowSize?host.windowSize():
        std::pair{host.scenes.host.width,host.scenes.host.height};
    const auto& rect=hover->rect;
    const auto& box=tooltip->group->rect;
    const int w=rect.x1-rect.x0,tw=box.x1-box.x0,th=box.y1-box.y0;
    const float offset=HudTooltipSettings::renderOffset;
    const float edge=HudTooltipSettings::screenCheck;
    auto truncate=[](float f) {
        return f>=-0x1p31f && f<0x1p31f?int(f):std::numeric_limits<int>::min();
    };

    // The vertical tests reserve twice the panel height. In the middle
    // of the screen, a control near a side edge gets a horizontal tip.
    int y=truncate(float(-th)-offset);
    if (rect.y0-2*th<=0) y=truncate(float(th)+offset);
    else if (rect.y1+2*th<height &&
             (float(rect.x0)-edge<=0 || float(rect.x1)+edge>=float(width))) y=0;

    // Each width is halved separately. The right-hand check includes
    // the control's own width, even when the two centers coincide.
    int x=w/2-tw/2;
    if (rect.x0+x<=0) x=y?truncate(float(w/2)-offset):truncate(float(w)+offset);
    else if (rect.x1+tw+x>=width)
        x=y?truncate(float(w/2-tw)+offset):truncate(float(-tw)-offset);
    tooltip->Move(*hover,x,y);
    tooltip->Show(true);
}

void HudController::SceneHidden(const Scene* scene) {
    auto* focus=host.worldFocus?host.worldFocus():nullptr;
    auto* current=host.scenes.host.current;
    if (!focus || !scene || !current) return;
    for (auto* layer:scene->Layers()) {
        if (layer==current) {
            focus->refresh=true;
            break;
        }
    }
}

void HudController::SceneShown(const Scene* scene) {
    auto* focus=host.worldFocus?host.worldFocus():nullptr;
    if (focus && scene && !host.scenes.host.current) focus->refresh=true;
}
} // namespace Moho::ui
