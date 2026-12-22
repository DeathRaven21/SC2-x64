#include "SkirmishMenu.h"
#include "MauiEvent.h"
#include "UISceneNavigation.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
namespace {
constexpr auto selectCue="SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Generic_Select";
constexpr auto highlightCue="SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Generic_Highlight";
constexpr auto launchCue="SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Launch";
constexpr auto startCue="SC2/SC2/Interface/XBOX360/Live/snd_UI_360_Live_Generic_Highlight";
constexpr auto removeCue="SC2/SC2/Interface/XBOX360/Research/snd_UI_360_Research_Buy_Experimental";
} // namespace

bool SkirmishMenu::PadButton(const MauiEvent& event) {
    if (event.type!=MET_JoystickButtonRelease) return false;
    const int seat=int(unsigned(controllerRow)-4);
    switch (event.button) {
    case EMJB_B:
        if (multiplayer) ConfirmLeave();
        else Leave();
        if (host.backSound) host.backSound("SC2/UI/Controller/snd_UI_controler_unit_Back");
        break;
    case EMJB_Start:
        if (Current() && host.session->Active()) {
            if (host.requestLaunch) host.requestLaunch();
            else RequestLaunch();
            if (host.selectionSound) host.selectionSound(launchCue);
        }
        break;
    case EMJB_A:
        if (controllerRow==3) {
            if (host.openExclusions) host.openExclusions();
        } else if (unsigned(seat)<4) OpenPlayer(seat);
        else break;
        if (host.selectionSound) host.selectionSound(selectCue);
        break;
    case EMJB_LeftShoulder:
        if (unsigned(seat)<4) {
            StepStart(seat,true);
            if (host.selectionSound) host.selectionSound(startCue);
        }
        break;
    default:
        break;
    }
    return true;
}

void SkirmishMenu::RemoveSeat() {
    int seat=int(unsigned(controllerRow)-4);
    GSMPlayerData player;
    ReadPlayer(seat,player);
    if (!player.mUnknown2A) {
        SetAI(seat,0);
        return;
    }
    names.Release(player.mUnknown29,player.mUnknown40.c_str());
    unsigned reason=0;
    if (host.session->RemovePlayer(player,reason) && host.selectionSound)
        host.selectionSound(removeCue);
}

void SkirmishMenu::PadAnalog(const MauiEvent& event) {
    if (event.type!=MET_JoystickAnalogMotion || event.axis!=EMJA_LeftThumbstick) {
        if (event.axis==EMJA_RightTrigger && Current() && host.session->Active() && event.trigger<50) {
            const bool blocked=triggerBlocked;
            triggerBlocked=false;
            if (!blocked) RemoveSeat();
        }
        return;
    }
    const int x=event.joystickX,y=event.joystickY;
    if ((std::abs(x)<=7849 && std::abs(y)<=7849) || !Current()) return;
    auto* target=ui::Navigate(controllerFocus,0,event.sampleX,event.sampleY,180.f,2,false);
    if (target && target!=controllerFocus && std::abs(x)<std::abs(y)) {
        auto name=gpg::STR_ToLower(target->name.c_str());
        int setting=-1;
        for (int j=0;j<4;++j)
            if (name==gpg::STR_Printf("set%d_bg",j+1)) setting=j;
        if (setting>=0 && host.session->Active()) {
            if (!setting && host.selectHost) host.selectHost();
            else SelectSetting(setting);
        } else {
            const int row=setting>=0?1:target->selectionIndex;
            if (host.selectSeat) host.selectSeat(row);
            else SelectSeat(row);
        }
        if (host.selectionSound) host.selectionSound(highlightCue);
        return;
    }
    if (!Current() || !host.session->Active()) return;
    if (controllerRow==0) {
        if (std::abs(x)>7849) CycleMap(x>0);
        SubmitMap(false);
    } else if (controllerRow==1 || controllerRow==2) {
        if (std::abs(x)>7849) CycleOption(controllerRow==1?"Victory":"NoRushOption",x>0);
    } else return;
    if (host.selectionSound) host.selectionSound(selectCue);
}
} // namespace Moho
