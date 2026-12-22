#include "MainMenu.h"
#include "FrontendSessionArgs.h"
#include "LiveMenu.h"
#include "MauiEvent.h"

namespace Moho {
std::string MainMenu::Localized(const char* table,const char* key) const {
    return host.localize?host.localize(table,key):key;
}

void MainMenu::ExitDialog(bool controller) {
    MainMenuDialog prompt;
    prompt.cancel=Localized(nullptr,controller?"dialog_cancel":"dialog_no");
    prompt.accept=Localized(nullptr,controller?"dialog_ok":"dialog_yes");
    prompt.message=Localized("exit_dialog","message");
    prompt.confirm=host.exit;                                                  // 0xc5acf0, 0xc5b180
    if (host.dialog) host.dialog(prompt);
}

void MainMenu::ShowGroup(const std::string& name) {                             // 0xc5aac0
    if (menu) for (auto* group:{"g_campaign_options","g_skirmish_options",
                               "g_multiplayer_options","g_extras_options"}) {
        if (auto* e=menu->Find(group)) e->SetVisible(name==group);
    }
    if (name=="g_multiplayer_options" && !host.allowMultiplayer) {
        MainMenuDialog warning;
        warning.accept=Localized(nullptr,"dialog_ok");
        warning.message=Localized("multiplayer_general","mod_detected_warning");
        if (host.dialog) host.dialog(warning);
    }
}

void MainMenu::RequestCampaign() {
    Activate(false);
    if (host.campaign) host.campaign(true);
}

// The separate controller transition is not the registered Live action.
void MainMenu::RequestLive(LiveMenu& live) {
    Activate(false);
    if (host.controller) live.Activate(true);
}

bool MainMenu::ForceExitToWindows() const {
    if (host.exit) host.exit();
    return true;
}

void MainMenu::RequestSkirmish() {
    Activate(false);
    FrontendSessionArgs args;
    if (host.dlcEnabled && *host.dlcEnabled && host.activateMods) host.activateMods();
    if (!host.catalogReady && host.loadSetup) host.loadSetup(true,true);
    if (host.openSession && host.openSession(args,0)) {
        if (host.loadSetup) host.loadSetup(true,host.dlcEnabled && *host.dlcEnabled);
        if (host.skirmish) host.skirmish(0,false);
    }
}

bool MainMenu::Dispatch(MainMenuAction action,const MauiEvent& event,ui::Element* source,
                        const std::string& argument) {
    using Action=MainMenuAction;
    const bool select=!host.controller || event.button==EMJB_A;
    switch (action) {
    case Action::Tooltip:                                                       // 0xc59af0
        if (menu && source) if (auto* label=menu->Find("label_tooltip"))
            label->style.text=Localized("main_menu_tooltips",source->name.c_str());
        break;
    case Action::Continue:if (host.resume) host.resume();break;                 // 0xc59bc0
    case Action::Tutorial:if (host.tutorial) host.tutorial();break;             // 0xc59c30
    case Action::Campaign:                                                      // 0xc59ca0
        if (select) RequestCampaign();
        break;
    case Action::Skirmish:if (select) RequestSkirmish();break;                  // 0xc59d50
    case Action::Live:case Action::Extras:break;                                // 0xc5a390, 0xc5a6f0
    case Action::Options:                                                       // 0xc5a750
        if (select) {
            if (host.controller) Activate(false);
            if (host.options) host.options(true);
        }
        break;
    case Action::Exit:ExitDialog(false);break;                                  // 0xc5a7e0
    case Action::LoadSkirmish:case Action::LoadCampaign:                        // 0xc5a9c0, 0xc5aa40
        if (host.savedGames) host.savedGames(1,action==Action::LoadCampaign,true);
        break;
    case Action::ShowGroup:ShowGroup(argument);break;
    case Action::Credits:RequestCredits();break;
    case Action::Replays:                                                       // 0xc5aef0
        if (host.replays) host.replays(1,true);
        if (host.requestPause && (!host.pauseBlocked || !*host.pauseBlocked)) host.requestPause();
        break;
    case Action::Button:                                                        // 0xc5afc0
        if (event.type!=MET_JoystickButtonRelease) return false;
        if (event.button==EMJB_Start) ExitDialog(true);
        break;
    case Action::ToggleDLC:                                                     // 0xc5b190
        if (host.setDLC) host.setDLC(!host.dlcEnabled || !*host.dlcEnabled);
        if (menu) if (auto* check=menu->Find("DLC_check"))
            check->SetVisible(host.dlcEnabled && *host.dlcEnabled);
        break;
    default:return host.external?host.external(action,event,source,argument):Multiplayer(action,event);
    }
    return true;
}
} // namespace Moho
