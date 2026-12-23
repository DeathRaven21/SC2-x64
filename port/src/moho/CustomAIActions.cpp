#include "CustomAIMenu.h"
#include "CustomAILobby.h"
#include "GameSessionManager.h"
#include "MauiEvent.h"

namespace Moho::UICustomAI {
namespace {
constexpr const char* bindings[]={
    "UICustomShowDropdown","UICustomAIPickSelection","UICustomAISetRange",
    "UICustomAISetNumber","UICustomAISetString","UICustomAIOK","UICustomAICancel"
};

bool Active(const Host& host) {
    return host.lobby && host.lobby->session && host.lobby->session->Active();
}
} // namespace

void Menu::Show(bool show,int playerSlot) {
    slot=playerSlot;
    if (!initialized) Initialize();
    else if (show) ResetPosition();
    if (!scene) return;
    if (show) {
        if (host.bind) {
            unsigned action=0;
            for (auto* name:bindings) host.bind(name,Action(action++));
        }
        if (slot<0) return;
        GSMPlayerData player;
        auto* session=host.lobby?host.lobby->session:nullptr;
        if (session && ReadSlot(*session,slot,player)) LoadPlayer(player);
        else if (!settings.empty()) LoadSettings(settings);
        else LoadDefinitions(ECAID_Easy);
        open=true;
        host.transitions.SetVisible(*scene,true);
        if (blocker) blocker->skipHit=Active(host);
        if (host.opened) host.opened();
    } else {
        if (open && host.closing) host.closing();
        if (host.unbind) for (auto* name:bindings) host.unbind(name);
        ShowDropdown(nullptr,true);
        ClearDefinitions();
        open=false;
        host.transitions.SetVisible(*scene,false);
    }
}

void Menu::Shutdown() {
    if (host.remove) host.remove("custom_ai");
    initialized=false;
    open=false;
}

bool Menu::Dispatch(Action action,const MauiEvent& event,ui::Element* trigger,ui::ListBox* source) {
    switch (action) {
    case Action::ShowDropdown:                                                  // 0xc3b420
        if (Active(host)) ShowDropdown(trigger,false);
        break;
    case Action::PickSelection:                                                 // 0xc3b4d0
        if (Active(host)) PickSelection(source?*source:list);
        break;
    case Action::SetRange:                                                      // 0xc3b570
        if (Active(host)) SetRange(trigger,event.keyCode!=1);
        break;
    case Action::SetNumber:                                                     // 0xc3b630
    case Action::SetString:                                                     // 0xc3b690
        break;
    case Action::OK:                                                           // 0xc3b6f0
        if (Active(host)) Save();
        Show(false,-1);
        break;
    case Action::Cancel:                                                       // 0xc3b790
        Show(false,-1);
        break;
    }
    return true;
}
} // namespace Moho::UICustomAI