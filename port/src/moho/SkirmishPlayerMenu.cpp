#include "SkirmishPlayerMenu.h"
#include "GSMDataCopy.h"
#include "SkirmishMenu.h"
#include "UISceneButton.h"
#include "UISceneNavigation.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
namespace {
constexpr auto alias="skirmish_player_options";
constexpr auto analog="FrontendPopupAnalogHandler";
constexpr auto button="FrontendPopupButtonHandler";
}

void SkirmishPlayerMenu::Initialize() {
    active=false;
    if (!host.controller) return;
    menu=host.load?host.load(alias,"frontend_popup"):nullptr;
    if (!menu) return;
    host.transitions.SetVisible(*menu,false);
    initialized=true;
}

void SkirmishPlayerMenu::Unbind() {
    if (host.unbind) {
        host.unbind(analog);
        host.unbind(button);
    }
}

void SkirmishPlayerMenu::Shutdown() {
    if (!host.controller) return;
    Unbind();
    if (host.remove) host.remove(alias);
    initialized=false;
    menu=nullptr;
    previousFocus=selected=nullptr;
}

void SkirmishPlayerMenu::Activate(bool show) {
    if (!host.controller) return;
    if (!initialized) Initialize();
    if (!menu) return;
    active=show;
    host.transitions.SetVisible(*menu,show);
    if (show) {
        for (auto* name:{"g_defaults","label_tooltip"})
            if (auto* item=menu->Find(name)) item->SetVisible(false);
        previousFocus=host.currentFocus?host.currentFocus():nullptr;
        if (host.focus) host.focus(menu->Find("g_selection_group"));
        if (host.bind) {
            host.bind(analog,SkirmishPlayerAction::Analog);
            host.bind(button,SkirmishPlayerAction::Button);
        }
    } else {
        if (host.focus) host.focus(previousFocus);
        previousFocus=nullptr;
        Unbind();
    }
}

void SkirmishPlayerMenu::CancelAdded() {
    if (!added || player.mUnknown2A) return;
    if (host.removeSeat) host.removeSeat(player.mUnknown28);
    else if (host.skirmish) host.skirmish->SetAI(player.mUnknown28,0);
}

void SkirmishPlayerMenu::Open(int nextMode,const GSMPlayerData& value,bool temporary) {
    mode=nextMode;
    player=value;
    gsm::RoundPlayer(player);
    added=temporary;
    Activate(true);
    if (!menu) return;
    selected=menu->Find("selection01");
    Display();
}

void SkirmishPlayerMenu::Highlight(ui::Element* control,bool show) {
    if (!control || !menu) return;
    ui::SetButtonState(*control,show?1:0,host.refresh);
    for (auto* pattern:{"sel0%d_arrow_l","sel0%d_arrow_r"}) {
        int row=int(unsigned(control->selectionIndex)+1);
        auto* arrow=menu->Find(gpg::STR_Printf(pattern,row).c_str());
        if (arrow) arrow->SetVisible(show);
    }
}

void SkirmishPlayerMenu::Select(ui::Element* item) {
    Highlight(selected,false);
    selected=item;
    Highlight(selected,true);
}

void SkirmishPlayerMenu::Confirm() {
    Activate(false);
    if (host.applyPlayer) host.applyPlayer(player);
    else if (host.skirmish) host.skirmish->ApplyPlayer(player);
}

bool SkirmishPlayerMenu::Dispatch(SkirmishPlayerAction action,const MauiEvent& event) {
    if (action==SkirmishPlayerAction::Button) {
        if (event.type!=MET_JoystickButtonRelease) return false;
        if (event.button==EMJB_B) {
            CancelAdded();
            Activate(false);
            if (host.backSound) host.backSound("SC2/UI/Controller/snd_UI_controler_Click_cancel");
        } else if (event.button==EMJB_A) {
            Confirm();
            if (host.selectionSound)
                host.selectionSound("SC2/SC2/Interface/XBOX360/FrontEnd/snd_UI_360_Frontend_Generic_Select");
        }
        return true;
    }
    if (event.type!=MET_JoystickAnalogMotion || event.axis!=EMJA_LeftThumbstick || !selected) return true;
    if (std::abs(int(event.joystickX))<=7849 && std::abs(int(event.joystickY))<=7849) return true;
    auto* next=ui::Navigate(selected,7,event.sampleX,event.sampleY,90.f,2,false);
    if (next && next!=selected && next->visible) {
        Select(next);
        if (host.selectionSound)
            host.selectionSound("SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Generic_Highlight");
    } else if (std::abs(int(event.joystickX))>7849) {
        if (host.cycle) host.cycle(event.joystickX<0);
        else Cycle(event.joystickX<0);
        if (host.selectionSound)
            host.selectionSound("SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Generic_Select");
    }
    return true;
}
} // namespace Moho
