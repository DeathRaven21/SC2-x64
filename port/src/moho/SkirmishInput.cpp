#include "SkirmishMenu.h"
#include "UIDialog.h"
#include "UISceneNavigation.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
namespace {
constexpr const char* dropdowns[]={"g_name_dropdown","g_team_dropdown","g_color_dropdown",
                                   "g_faction_dropdown","g_gametype_dropdown","lb_option","g_mapsel_dropdown"};
}

bool SkirmishMenu::HasOpenDropdown() const {
    // dropdownSource is the last CancelDropdown event source. The PC keeps
    // it after closing a popup to suppress a duplicate click (0xc7e9e0).
    // The permanent lb_mapsel_dropdown map list is not a popup.
    if (menu) for (auto* name:dropdowns)
        if (auto* item=menu->Find(name);item && item->visible) return true;
    return false;
}

void SkirmishMenu::CloseDropdowns() {
    if (!menu) return;
    for (auto* group:dropdowns)
        ui::SetVisibleByName(menu->Layers(),group,false);
    if (!Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        const int seat=player.mUnknown28+1;
        for (auto* type:{"team","color","faction","name"}) {
            auto arrow=gpg::STR_Printf("p%d_%s_downarrow",seat,type);
            ui::SetVisibleByName(menu->Layers(),arrow,!player.mUnknown2B);
        }
        for (auto* type:{"team","color","faction","name"}) {
            auto arrow=gpg::STR_Printf("p%d_%s_uparrow",seat,type);
            ui::SetVisibleByName(menu->Layers(),arrow,false);
        }
    }
    for (int i=2;i<=8;++i) {
        auto* down=menu->Find(gpg::STR_Printf("p%d_name_downarrow",i).c_str());
        auto* up=menu->Find(gpg::STR_Printf("p%d_name_uparrow",i).c_str());
        if (down && up && up->visible) {
            down->SetVisible(true);
            up->SetVisible(false);
        }
    }
}

void SkirmishMenu::ConfirmLeave() {
    auto lookup=[&](const char* table,const char* key) {
        return host.localize?host.localize(table,key):std::string(key);
    };
    auto cancel=lookup(nullptr,"dialog_cancel");
    auto ok=lookup(nullptr,"dialog_ok");
    auto message=lookup("exit_dialog","message");
    DialogRequest request;
    request.text=message.c_str();
    request.pause=true;
    request.labels={ok.c_str(),cancel.c_str(),nullptr};
    request.callbacks[0]=[weak=std::weak_ptr<Listeners>(listeners)] {
        if (auto state=weak.lock()) {
            std::lock_guard guard(state->lock);
            if (state->owner) state->owner->Leave();
        }
    };
    if (host.dialog) host.dialog(request);
}

bool SkirmishMenu::Dispatch(SkirmishAction action,ui::Element& source,const MauiEvent& event,
                            const std::string& argument) {
    using Action=SkirmishAction;
    const bool click=event.keyCode==1;
    switch (action) {
    case Action::Analog:
        PadAnalog(event);
        return true;
    case Action::Button:
        return PadButton(event);
    case Action::CancelDropdown:                                              // 0xc7e9e0
        if (click) {
            if (dropdownSource==&source) return true;
            dropdownSource=&source;
        }
        CloseDropdowns();
        return true;
    case Action::Launch:                                                      // 0xc7ea80
        if (click) {
            if (host.requestLaunch) host.requestLaunch();
            else RequestLaunch();
        }
        return true;
    case Action::AIToggle:                                                    // 0xc7eaf0
        if (click && menu) AIDropdown(source,argument);
        return true;
    case Action::TeamToggle:                                                  // 0xc7f120
    case Action::ColorToggle:                                                 // 0xc7f590
    case Action::FactionToggle:                                               // 0xc7fb60
        if (click && menu) PlayerDropdown(action,source,argument);
        return true;
    case Action::AISelect:                                                    // 0xc7f060
    case Action::TeamSelect:                                                  // 0xc7f4e0
    case Action::ColorSelect:                                                 // 0xc7fab0
    case Action::FactionSelect:                                               // 0xc7ff40
        if (click && menu) {
            CloseDropdowns();
            const char* group=action==Action::AISelect?"g_name_dropdown":
                              action==Action::TeamSelect?"g_team_dropdown":
                              action==Action::ColorSelect?"g_color_dropdown":"g_faction_dropdown";
            if (auto* panel=menu->Find(group)) {
                const int seat=int(unsigned(panel->userData)-1);
                if (action==Action::AISelect) {
                    if (menu->Find("lb_name_dropdown")) SetAI(seat,playerList.selected);
                } else {
                    const int value=std::atoi(argument.c_str());
                    if (action==Action::TeamSelect) SetTeam(seat,value);
                    else if (action==Action::ColorSelect) SetColor(seat,int(unsigned(value)-1));
                    else SetFaction(seat,int(unsigned(value)-1));
                }
            }
        }
        return true;
    case Action::MapSelect:                                                   // 0xc7fff0
        if (menu && menu->Find("lb_mapsel_dropdown")) {
            SelectMap(mapList.selected);
            CloseDropdowns();
        }
        return true;
    case Action::CheckSubmitChat:                                             // 0xc80080
        if (!active) return false;
        if (menu && (event.keyCode==13 || (int(event.type)==22 && click))) {
            auto* input=menu->Find("editbox_chat");
            if (input && input->visible && !input->style.text.empty()) {
                SubmitChat(input->style.text);
                input->style.text.clear();
                if (host.clearEdit) host.clearEdit(*input);
            }
        }
        return true;
    case Action::Back:                                                        // 0xc80180
        if (click) {
            CloseDropdowns();
            if (multiplayer) ConfirmLeave();
            else Leave();
        }
        return true;
    case Action::ShowExclusions:                                              // 0xc80360
        if (click) {
            if (host.openExclusions) host.openExclusions();
            CloseDropdowns();
        }
        return true;
    case Action::GameTypeOptions:                                             // 0xc803e0
        if (click) CloseDropdowns();
        return true;
    case Action::ShowGameOption:                                              // 0xc80460
        if (click) ShowGameOption(source,argument);
        return true;
    case Action::GameOptionSelect:                                            // 0xc805e0
        if (click) GameOptionSelect(source);
        return true;
    case Action::SelectFlag:                                                  // 0xc80670
        if (click) SelectFlag(source);
        return true;
    case Action::MuteToggle:                                                  // 0xc806f0
        if (click) MuteToggle(source);
        return true;
    case Action::ToggleVoice:                                                 // 0xc80770
        if (click) ToggleVoice();
        return true;
    case Action::TestPing:                                                    // 0xc807e0
        if (click && host.testPing) host.testPing();
        return true;
    case Action::SetPlayerReady:                                              // 0xc80850
        if (click) SetPlayerReady(source);
        return true;
    case Action::ObserveButton:                                               // 0xc808d0
        if (click) ObserveButton();
        return true;
    case Action::SelectAvatar:                                                // 0xc80940
        if (click) SelectAvatar(source);
        return true;
    default:
        return false;
    }
}
} // namespace Moho
