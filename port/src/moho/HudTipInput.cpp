#include "HudTipInput.h"
#include "DiskBdf.h"
#include "HudController.h"
#include "HudTooltip.h"
#include "MauiEvent.h"
#include "UISceneConsole.h"
#include <string_view>

namespace Moho::ui {
namespace {
// A direct launch has no title runtime to supply the strings table.
struct LocalStrings {
    BasicBDFLoadInterface files;
    SceneDisplay display;
    SceneRuntime runtime{files,display};
    explicit LocalStrings(lua_State* L) {
        SceneScriptHost source;
        source.state=L;
        source.loadFonts=[] {};
        source.exists=[](const char* file) { return std::string_view(file)=="/lua/ui/ui_strings.lua"; };
        runtime.scripts.Initialize(source);
    }
};
} // namespace

struct HudTipInput::State {
    std::unique_ptr<LocalStrings> local;
    HudControllerHost host;
    HudController hud{host};
    Element* previous=nullptr;

    State(lua_State* L,SceneRuntime* runtime,HudTooltip& tip,int width,int height)
        : local(runtime?nullptr:std::make_unique<LocalStrings>(L)),
          host(runtime?*runtime:local->runtime) {
        host.user=L;
        host.tooltip=&tip;
        host.windowSize=[width,height] { return std::pair{width,height}; };
    }

    void Dispatch(Element& item,EMauiEventType type) {
        MauiEvent event;
        event.type=type;
        item.Dispatch(event,[this](Element& target,const MauiEvent&,const char* action,const char* arg) {
            if (std::string_view(action)=="ShowToolTip") return hud.ShowTip(target,arg);
            if (std::string_view(action)=="HideToolTip") return hud.HideTip();
            return false;
        });
    }
};

HudTipInput::HudTipInput(lua_State* L,SceneRuntime* runtime,HudTooltip& tip,int width,int height)
    : state(std::make_unique<State>(L,runtime,tip,width,height)) {}
HudTipInput::~HudTipInput()=default;

void HudTipInput::Resize(int w,int h) {
    state->host.windowSize=[w,h] { return std::pair{w,h}; };
}

void HudTipInput::Update(Element* over,bool enabled,float elapsed) {
    auto& hud=state->hud;
    hud.tipsEnabled=enabled;
    if (!enabled) over=nullptr;
    if (state->previous!=over) {
        if (state->previous) state->Dispatch(*state->previous,MET_MouseExit);
        state->previous=over;
        if (over) state->Dispatch(*over,MET_MouseEnter);
    }
    // Construction and objectives can use this same panel between hovers.
    if (hud.hover) hud.Update(elapsed);
}
} // namespace Moho::ui
