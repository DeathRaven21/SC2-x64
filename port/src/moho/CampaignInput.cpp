#include "CampaignMenu.h"
#include "Disk.h"
#include "SoundManager.h"
#include "gpg/Str.h"
#include <cstdlib>
#include <vector>

namespace Moho {
namespace {
constexpr auto back="SC2/UI/Controller/snd_UI_controler_unit_Back";
void Visible(ui::Scene* scene,const char* name,bool visible) {
    if (scene) if (auto* control=scene->Find(name)) control->SetVisible(visible);
}
} // namespace

void CampaignMenu::Check(ui::Element* control,bool force) {
    if (!control || (!force && control->checked)) return;
    control->checked=true;
    if (host.check) host.check(*control);
}

void CampaignMenu::Play(const char* key) {
    const char* value=Sound(key);
    if (host.play) { host.play(value);return; }
    SoundHandle sound;
    if (value && SoundManager::Get().GetEvent(value,sound)) sound.Start();
}
void CampaignMenu::StartWithSound() {
    Play("launch");
    RequestLaunch();
}

void CampaignMenu::EvictMovies() {
    for (auto* path:{"/movies/UEF_load.usm","/movies/cybran_load.usm","/movies/illuminate_load.usm"}) {
        if (host.evict) host.evict(path);
        else DISK_Evict(path);
    }
}
void CampaignMenu::ToMainMenu() {
    Activate(false);
    EvictMovies();
    host.mainMenu(true);
}

void CampaignMenu::Step(int direction) {
    SelectOperation(direction>0?Next():Previous());
}
void CampaignMenu::UpdateDifficulty() {
    if (host.refreshDifficulty) host.refreshDifficulty();
    else ShowDifficulty();
}

void CampaignMenu::ToggleDifficulty() {
    CycleDifficulty();
    UpdateDifficulty();
}

bool CampaignMenu::Dispatch(CampaignAction action,const MauiEvent& event,ui::Element* source,
                            const std::string& argument) {
    const bool click=event.keyCode==1;
    switch (action) {
    case CampaignAction::JoystickButton:                                       // 0xc31150
        if (event.type!=MET_JoystickButtonRelease) return false;
        switch (event.button) {
        case EMJB_B:
            if (host.navigation) *host.navigation=false;
            if (selection && host.focus)
                if (auto* wheel=selection->Find("rs_menu_wheel")) host.focus(wheel);
            EvictMovies();
            if (selection) host.transitions.SetVisible(*selection,true);
            if (menu) host.transitions.SetVisible(*menu,false);
            Visible(host.backdrop,"g_rings",true);
            if (host.backSound) host.backSound(back);
            break;
        case EMJB_Start:StartWithSound();break;
        case EMJB_X:
            if (faction!="Tutorial") {
                ToggleDifficulty();
                Play("select");
            }
            break;
        case EMJB_Y:
            host.savedGames(1,true,true);
            Play("select");
            break;
        default:break;
        }
        break;
    case CampaignAction::SelectButton:                                         // 0xc31440
        if (event.type==MET_JoystickButtonRelease && event.button==EMJB_B) {
            ToMainMenu();
            if (host.backSound) host.backSound(back);
        }
        break;
    case CampaignAction::JoystickAnalog:                                       // 0xc31550
        if (event.type==MET_JoystickAnalogMotion && event.axis==EMJA_LeftThumbstick) {
            if (event.joystickX>=7850) Step(1);
            else if (event.joystickX<=-7850) Step(-1);
            else break;
            Play("highlight");
        }
        break;
    case CampaignAction::SelectFaction:                                        // 0xc316a0
        SelectFaction(argument);
        if (host.controller) {
            Visible(menu,"x",argument!="Tutorial");
            Visible(menu,"label_x_context",argument!="Tutorial");
        } else Visible(menu,"btn_difficulty",argument!="Tutorial");
        break;
    case CampaignAction::Tooltip:                                              // 0xc317a0
        if (source && selection) if (auto* label=selection->Find("label_tooltip"))
            label->style.text=host.tooltip?host.tooltip("select_campaign_tooltips",source->name.c_str()):source->name;
        break;
    case CampaignAction::ToMainMenu:if (click) ToMainMenu();break;              // 0xc31870
    case CampaignAction::Start:if (click) RequestLaunch();break;                  // 0xc31930
    case CampaignAction::Next:if (click) Step(1);break;                         // 0xc319a0
    case CampaignAction::Previous:if (click) Step(-1);break;                    // 0xc31a10
    case CampaignAction::Progress:                                             // 0xc31aa0
        if (click) {
            std::vector<std::string> parts;
            gpg::STR_GetTokens(argument.c_str(),",",&parts);
            if (parts.size()<2) break;
            if (menu) Check(menu->Find(parts[0].c_str()));
            SelectOperation(int(unsigned(std::atoi(parts[1].c_str()))-1u));
        }
        break;
    case CampaignAction::Difficulty:if (click) ToggleDifficulty();break;         // 0xc31bb0
    case CampaignAction::Load:if (click) host.savedGames(1,true,true);break;    // 0xc31c20
    case CampaignAction::SkipNIS:                                              // 0xc31cb0
        skipNIS=!skipNIS;
        Visible(menu,"skip_nis_check",skipNIS);
        break;
    }
    return true;
}
} // namespace Moho