#include "OptionsMenu.h"
#include "UIDialog.h"
#include "UISceneNavigation.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
void OptionsMenu::Confirm(bool overwrite) {
    auto text=[&](const char* table,const char* key) {
        return host.localize?host.localize(table,key):std::string(key);
    };
    auto no=text(nullptr,"dialog_no");
    auto yes=text(nullptr,"dialog_yes");
    auto message=overwrite?text("x360_warning","prefs_corrupted_overwrite"):text("options","options_cancel");
    DialogRequest request;
    request.text=message.c_str();
    request.labels={yes.c_str(),no.c_str(),nullptr};
    request.pause=true;
    request.callbacks[0]=[this,overwrite] {
        if (overwrite) SavePreferences();
        else CancelPage();
    };
    if (host.dialog) host.dialog(request);
}

void OptionsMenu::FinishPage(ui::Element* button) {
    Highlight(button,0);
    SceneVisible(page,false);
    page=nullptr;
}
void OptionsMenu::CancelPage() {
    SetVisible(true);
    FinishPage(selected);
}

bool OptionsMenu::Button(const MauiEvent& event,const char* argument) {
    if (event.type!=MET_JoystickButtonRelease) return false;
    switch (event.button) {
    case EMJB_B:
        Confirm(false);
        BackSound();
        break;
    case EMJB_Y: {
        if (host.selectionSound)
            host.selectionSound("SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Generic_Select");
        std::vector<std::string> groups;
        gpg::STR_GetTokens(argument,",",&groups);
        for (auto& group:groups) ResetGroup(group);
        break;
    }
    case EMJB_A: {
        if (host.selectionSound)
            host.selectionSound("SC2/SC2/Interface/XBOX360/FrontEnd/snd_UI_360_Frontend_Generic_Select");
        auto* button=selected;
        if (button && button->kind==ui::Kind::Button && host.controlEvent) {
            MauiEvent press;
            press.type=EMauiEventType(22);
            press.x=press.y=-1;
            if (host.controlEvent(*button,press)) return true;
        }
        SaveValues(false,false);
        SetVisible(true);
        FinishPage(button);
        if (PreferencesBlocked()) Confirm(true);
        break;
    }
    default:break;
    }
    return true;
}

void OptionsMenu::Analog(const MauiEvent& event) {
    if (event.type!=MET_JoystickAnalogMotion || event.axis!=EMJA_LeftThumbstick || !selected) return;
    if (std::abs(int(event.joystickX))<=7849 && std::abs(int(event.joystickY))<=7849) return;
    auto* next=ui::Navigate(selected,7,event.sampleX,event.sampleY,90.f,0,false);
    if (next && next!=selected && next->visible) SelectRow(next);
    else if (std::abs(int(event.joystickX))>7849)
        CycleRow(selected->selectionIndex,event.joystickX<0);
}
} // namespace Moho
