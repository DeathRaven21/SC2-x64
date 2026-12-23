#include "HudGroups.h"
#include "Console.h"
#include "MauiEvent.h"
#include "UISceneConsole.h"
#include "UISceneNavigation.h"
#include "UserOrder.h"

namespace Moho::ui {
namespace {
constexpr const char* alias="group_selection";
constexpr const char* action="GroupsJoystickButtonHandler";
constexpr const char* descriptions[]{"select_air","select_land","select_sea"};
constexpr const char* overlays[]{"l_up_flash","l_rt_flash","l_dn_flash"};
constexpr const char* kinds[]{"AIR","LAND","NAVAL"};
} // namespace

HudGroupsHost::HudGroupsHost(SceneActions& table,SceneStack* stack):actions(table) {
    if (stack) {
        load=[stack](const char* key,const char* name){ return stack->Load(key,name); };
        remove=[stack](const char* key){ stack->Remove(key); };
    }
}
HudGroupsHost::HudGroupsHost(SceneRuntime& ui):HudGroupsHost(ui.actions,&ui.stack) {
    focus=[&ui](Element* item){ ui.ticks.SetFocus(item); };
}
void HudGroupsHost::BindPlayer(Console& registry,UserOrderContext& orders) {
    console=&registry;
    clear=[&orders]{ orders.Select({},true); };
}

HudGroups::~HudGroups() {
    if (panel || bound) Shutdown();
}

void HudGroups::Initialize() {
    if (panel || bound) Shutdown();
    if (!host.controller) return;
    panel=host.load?host.load(alias,alias):nullptr;
    auto size=host.actions.Size();
    host.actions.Bind(action,[this](Element&,const MauiEvent& e,const std::string&) {
        return Handle(e);
    });
    bound=host.actions.Size()!=size;
    Show(false);
}

void HudGroups::Shutdown() {
    if (bound) host.actions.Unbind(action);
    bound=false;
    panel=nullptr;
    if (host.remove) host.remove(alias);
}

void HudGroups::Show(bool state) {
    if (!host.controller || !panel) return;
    if (state && !host.hidden) {
        host.transitions.SetVisible(*panel,true);
        if (host.focus) host.focus(panel->Find("l_abils"));
        if (host.gestures) host.gestures(false);
        if (host.worldInput) host.worldInput(false);
        Label("");
        ClearFlashes();
        first=true;
        for (auto& bit:toggled) bit=false;
    } else {
        host.transitions.SetVisible(*panel,false);
        if (host.focus) host.focus(host.worldFocus);
        if (host.gestures) host.gestures(true);
        if (host.worldInput) host.worldInput(true);
    }
    requested=state;
}

void HudGroups::Label(const std::string& text) {
    if (!panel) return;
    if (auto* e=panel->Find("label_abil_name")) {
        if (host.label) host.label(*e,text);
        else e->style.text=text;
    }
}

void HudGroups::ClearFlashes() {
    if (panel) SetVisibleByName(panel->Layers(),"_flash",false);
}

void HudGroups::Flash(const std::string& name) {
    ClearFlashes();
    if (panel)
        if (auto* item=panel->Find(name.c_str())) item->SetVisible(true);
}

void HudGroups::ClearSelection() {
    if (first && host.clear) host.clear();
    first=false;
}

bool HudGroups::Handle(const MauiEvent& event) {
    if (event.type==MET_JoystickButtonRelease && event.button==EMJB_RightShoulder) {
        Show(false);
        return false;
    }
    Group group;
    switch (event.button) {
    case EMJB_DPadUp: group=Air;break;
    case EMJB_DPadRight: group=Land;break;
    case EMJB_DPadDown: group=Naval;break;
    default:return false;
    }
    if (event.type==MET_JoystickButtonPress) {
        auto* key=descriptions[group];
        Label(host.localize?host.localize("x360_select_units_menu",key):key);
        Flash(overlays[group]);
    } else if (event.type==MET_JoystickButtonRelease) {
        if (event.modifiers&0x200) first=false;
        else ClearSelection();
        const char* suffix=Get(group)?" +remove":"";
        Set(group,!Get(group));
        if (host.console) host.console->ExecuteFormat(
            "UI_SelectByCategory +inview +selectengineerslast +add %s MOBILE%s",kinds[group],suffix);
        ClearFlashes();
        Label("");
    }
    return false;
}
} // namespace Moho::ui
