#include "StretchCursor.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "ScriptColor.h"
#include "UISceneConsole.h"
#include "WorldViewPad.h"
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr const char* cursor="cursor";
float NumericField(const LuaObject& table,const char* key) {
    auto value=LuaRawField(table,key);
    if (!value.Push()) return 0;
    auto* L=value.State();
    float result=float(lua_tonumber(L,-1));
    lua_pop(L,1);
    return result;
}
} // namespace

void ReticleHost::Attach(ui::SceneRuntime& runtime) {
    device=runtime.host.device;
    textures=&runtime.textures;
    dispatch=[&runtime](ui::Element& widget,const MauiEvent& event) {
        runtime.ticks.Dispatch(widget,event);
    };
    load=[&runtime](const char* alias,const char* name) { return runtime.stack.Load(alias,name); };
    remove=[&runtime](const char* alias) { runtime.stack.Remove(alias); };
    width=runtime.host.width;
    height=runtime.host.height;
}

UIReticleManager::UIReticleManager(ReticleHost& host) : host(host) {}

UIReticleManager::~UIReticleManager() {
    if (panel.scene) Shutdown();
    else Unbind();
}

int UIReticleManager::AreaMode() const {
    return host.world?host.world->pad.areaMode:areaMode;
}

bool UIReticleManager::Initialize() {
    if (panel.scene || !host.lua) return false;
    if (host.controller) {
        auto* scene=panel.scene=host.load?host.load(cursor,cursor):nullptr;
        if (!scene) return false;
        stretch=scene->Find("stretch_cursor");
        buttonA=scene->Find("button_a");
        buttonX=scene->Find("button_x");
        buttonY=scene->Find("button_y");
        floatingY=scene->Find("button_y_float");
        icon=scene->Find("icon_mode");
        unselected=scene->Find("reticle_noselection");
        selected=scene->Find("reticle_selection");
        attack=scene->Find("reticle_attack");
        overlays={scene->Find("overlay_button_a"),scene->Find("overlay_button_x"),
                  scene->Find("overlay_button_y"),scene->Find("overlay_modal")};
        connector=scene->Find("stretch_connector");
        if (stretch) stretch->SetVisible(false);
        if (connector) connector->SetVisible(false);
        reticle=LuaImportedField(host.lua,"/lua/ui/game/reticlesettings.lua","reticle_settings");
        floatOffset=NumericField(reticle,"float_y_offset");
        disabledAlpha=NumericField(reticle,"disable_alpha");
        upAlpha=NumericField(reticle,"up_alpha");
        downAlpha=NumericField(reticle,"down_alpha");
        orders=LuaImportedField(host.lua,"/lua/ui/game/Commands/orderstable.lua","UIOrdersTable");
        pointers={scene->Find("pointer_default"),scene->Find("pointer_ally"),
                  scene->Find("pointer_enemy"),scene->Find("pointer_neutral")};
    }
    auto settings=LuaImportedField(host.lua,"/lua/ui/paintsettings.lua","paint_settings");
    if (!LuaIsNil(settings)) {
        paint.selectColor=SCR_Color(LuaRawField(settings,"select_color"));
        paint.attackColor=SCR_Color(LuaRawField(settings,"attack_color"));
        paint.minRadius=NumericField(settings,"paint_select_min_radius");
        paint.maxRadius=NumericField(settings,"paint_select_max_radius");
        paint.minZoom=NumericField(settings,"paint_select_min_zoom");
        paint.maxZoom=NumericField(settings,"paint_select_max_zoom");
        paint.delay=NumericField(settings,"paint_select_delay");
    }
    mode=pointer=0;
    cursorId=0x80000000u;
    areaMode=WorldViewPad::held=0;
    if (host.world) {
        host.world->pad.areaMode=0;
        // 0xc2372b and 0xc23848 convert paint_select_delay on A presses.
        // The context timer uses the separate 0x151df40 setting.
        host.world->pad.acceptDelay=paint.delay>=-0x1p31f && paint.delay<0x1p31f
            ?int(paint.delay):std::numeric_limits<int>::min();
    }
    Register(host.lua);
    Enable(true);
    return true;
}

void UIReticleManager::Enable(bool state) {
    panel.enabled=state;
    if (host.controller && panel.scene) {
        panel.events.SetVisible(*panel.scene,state);
        panel.events.SetVisible(*panel.scene,state && !host.hidden);
    }
}

void UIReticleManager::Shutdown() {
    Unbind();
    panel.scene=nullptr;
    panel.enabled=false;
    stretch=buttonA=buttonX=buttonY=floatingY=nullptr;
    icon=unselected=selected=attack=connector=nullptr;
    pointers={};
    overlays={};
    buttons={};
    if (host.remove) host.remove(cursor);
}
} // namespace Moho
