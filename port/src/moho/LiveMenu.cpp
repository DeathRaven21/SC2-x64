#include "LiveMenu.h"
#include "MauiEvent.h"

namespace Moho {
namespace {
using Action=LiveMenuAction;
struct Binding { const char* name; Action action; };
constexpr Binding callbacks[]{
    {"UpdateLiveToolTip",Action::Tooltip},
    {"RequestParty",Action::Party},
    {"RequestPrivate",Action::Private},
    {"RequestStandardMatch",Action::Standard},
    {"RequestRankedMatch",Action::Ranked},
    {"RequestLeaderboards",Action::Leaderboards},
    {"RequestMarketPlace",Action::Marketplace},
    {"LiveJoystickButtonHandler",Action::Button}
};
} // namespace

void LiveMenu::Initialize() {
    active=false;
    if (!host.controller) return;
    menu=host.load("live_menu","frontend_live");
    if (menu) host.transitions.SetVisible(*menu,false);
    for (const auto& entry:callbacks) host.bind(entry.name,entry.action);
    if (!menu) return;
    for (auto* name:{"b_rankings","b_marketplace"}) if (auto* item=menu->Find(name)) {
        item->enabled=false;
        if (host.refresh) host.refresh(*item);
    }
    if (host.configureWheel)
        if (auto* wheel=menu->Find("rs_menu_wheel")) host.configureWheel(*wheel,false);
}

void LiveMenu::Shutdown() {
    if (!host.controller) return;
    for (const auto& entry:callbacks) host.unbind(entry.name);
    host.remove("live_menu");
    menu=nullptr;
    active=false;
}

void LiveMenu::Activate(bool show) {
    if (!host.controller || !menu) return;
    active=show;
    host.transitions.SetVisible(*menu,show);
    auto* target=show?menu->Find("rs_menu_wheel"):host.defaultFocus;
    if (target && host.focus) host.focus(target);
    if (host.frameUpdates) host.frameUpdates(show);
    if (host.navigation) *host.navigation=!show;
}

bool LiveMenu::Dispatch(LiveMenuAction action,const MauiEvent& event,ui::Element* source) {
    switch (action) {
    case Action::Tooltip:
        if (source && menu) if (auto* label=menu->Find("label_tooltip"))
            label->style.text=host.localize?host.localize("live_menu_tooltips",source->name.c_str()):source->name;
        return true;
    case Action::Marketplace:return true;
    case Action::Button:
        if (event.type!=MET_JoystickButtonRelease && int(event.type)!=22) return false;
        if (event.button==EMJB_B) {
            Activate(false);
            if (host.mainMenu) host.mainMenu(true);
            if (host.backSound) host.backSound("SC2/UI/Controller/snd_UI_controler_unit_Back");
        }
        return true;
    default:return false;
    }
}
} // namespace Moho
