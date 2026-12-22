#include "LeaderboardMenu.h"
#include "LiveMenu.h"
#include "MauiEvent.h"
#include "UISceneRadio.h"

namespace Moho {
namespace {
constexpr const char* analog="LeaderboardJoystickAnalogHandler";
constexpr const char* button="LeaderboardJoystickButtonHandler";
constexpr const char* buttons[]={"btn_mpskill","btn_mpwins","btn_spcampaign"};
constexpr int maxima[]={1,6,2};
constexpr const char* labels[][7]={
    {"sbt_annihilation","sbt_supremacy"},
    {"wbt_annihilation_monthly","wbt_annihilation_lifetime","wbt_supremacy_monthly",
     "wbt_supremacy_lifetime","wbt_uef_wins_monthly","wbt_cybran_wins_monthly",
     "wbt_illuminate_wins_monthly"},
    {"cbt_easy","cbt_medium","cbt_hard"}
};

void Clear(ui::Element* item) {
    if (item) item->style.text.clear();
}
} // namespace

LeaderboardMenu::LeaderboardMenu(LeaderboardMenuHost& services)
    : host(services),updater(services.worker) {}

void LeaderboardMenu::Initialize() {
    if (!host.controller || !host.load) return;
    scene=host.load("leaderboards","frontend_leaderboard");
    if (!scene) return;
    host.transitions.SetVisible(*scene,false);
    active=false;
    if (!host.controller) return;
    if (host.bind) {
        host.bind(analog,LeaderboardAction::Analog);
        host.bind(button,LeaderboardAction::Button);
    }
    for (int table=0;table<3;++table) for (int i=0;i<12;++i) {
        auto& row=rows[table][i];
        auto suffix=std::to_string(i+1);
        std::string type=table==0?"mps":table==1?"mpw":"spc";
        auto find=[&](const char* field) {
            return scene->Find(("label_"+type+"_"+field+"_p"+suffix).c_str());
        };
        row.group=scene->Find(("g_"+type+"_p"+suffix).c_str());
        row.rank=find("rank");
        row.player=find("gamertag");
        if (table!=2) row.games=find("totalgames");
        if (table==1) row.wins=find("wins");
        if (table!=0) row.score=find("totalscore");
        if (table==0) row.skill=find("trueskill");
        if (table==2) {
            row.high=find("opscorehigh");
            row.average=find("opscoreavg");
        }
        Clear(row.rank);Clear(row.player);Clear(row.games);Clear(row.wins);
        Clear(row.score);Clear(row.skill);Clear(row.high);Clear(row.average);
    }
    for (int i=0;i<12;++i) {
        auto* item=scene->Find(("btn_listbg_"+std::to_string(i+1)).c_str());
        for (auto& table:rows) table[i].background=item;
    }
    if (active) {
        Select(0,false);
        for (int i=0;i<3;++i) SetOption(i,0,false);
        Refresh();
    }
    initialized=true;
}

void LeaderboardMenu::Shutdown() {
    if (host.controller) {
        if (host.unbind) {
            host.unbind(analog);
            host.unbind(button);
        }
        if (host.remove) host.remove("leaderboards");
        scene=nullptr;
        rows={};
    }
    initialized=false;
}

void LeaderboardMenu::Close() {
    if (!initialized) Initialize();
    active=false;
    if (scene) host.transitions.SetVisible(*scene,false);
    if (host.frameUpdates) host.frameUpdates(false);
    updater.Stop();
    busy=false;
    if (host.controller && host.navigation) *host.navigation=false;
}

void LeaderboardMenu::UpdateTitle() {
    auto* item=scene?scene->Find("label_type"):nullptr;
    if (!item) return;
    const char* key=labels[0][0];
    if (unsigned(category)<3 && unsigned(options[category])<=unsigned(maxima[category]))
        key=labels[category][options[category]];
    item->style.text=host.localize?host.localize("leaderboards",key):key;
}

void LeaderboardMenu::Refresh() {
    if (updater.Running()) return;
    busy=pending=true;
    updater.Reset();
    updater.Start();
}

void LeaderboardMenu::Select(int next,bool refresh) {
    if (busy) return;
    category=next;
    if (unsigned(next)<3 && scene) {
        auto* target=scene->Find(buttons[next]);
        if (!busy) UpdateTitle();
        if (target) {
            ui::SceneRadio radio;
            (host.radio?*host.radio:radio).Select(*target,true,true);
        }
    }
    if (refresh) Refresh();
}

void LeaderboardMenu::SwitchCategory() {                                       // 0xc575a0,0xc57610
    // Both trigger directions skip the wins category and use the same pair.
    if (category==0 || category==2) Select(2-category,true);
}

void LeaderboardMenu::SetOption(int table,int option,bool refresh) {
    if (busy || unsigned(table)>=3) return;
    options[table]=option;
    UpdateTitle();
    if (refresh) Refresh();
}

void LeaderboardMenu::Step(int direction) {
    if (busy || unsigned(category)>=3) return;
    int current=options[category],maximum=maxima[category];
    int next=direction<0?(current?current-1:maximum):(current==maximum?0:current+1);
    SetOption(category,next,true);
}

void LeaderboardMenu::Up() {
    if (selected>0) --selected;
    else if (first) --first;
}

void LeaderboardMenu::Down() {
    if (selected<11 && selected<total-first-1) ++selected;
    else if (first+12<total) ++first;
}

void LeaderboardMenu::ToggleFilter() {
    filter=!filter;
    Refresh();
}

void LeaderboardMenu::Analog(const MauiEvent& event) {
    if (updater.Running()) return;
    if (event.axis==EMJA_LeftThumbstick) {
        if (event.joystickY>0x1ea9) Up();
        else if (event.joystickY< -0x1ea9) Down();
    } else if (event.axis==EMJA_LeftTrigger || event.axis==EMJA_RightTrigger) {
        bool& held=event.axis==EMJA_LeftTrigger?leftHeld:rightHeld;
        if (held) {
            if (event.trigger<50) held=false;
        } else if (event.trigger>200) {
            SwitchCategory();
            held=true;
        }
    }
}

void LeaderboardMenu::Button(const MauiEvent& event) {
    if ((updater.Running() && event.button!=EMJB_B) || event.type!=MET_JoystickButtonRelease) return;
    switch (event.button) {
    case EMJB_B:
        Close();
        if (host.controller && host.live) host.live->Activate(true);
        if (host.backSound) host.backSound("SC2/UI/Controller/snd_UI_controler_unit_Back");
        break;
    case EMJB_A:
        if (host.selectSound)
            host.selectSound("SC2/SC2/Interface/XBOX360/FrontEnd/snd_UI_360_Frontend_Generic_Select");
        break;
    case EMJB_LeftShoulder: Step(-1);break;
    case EMJB_RightShoulder: Step(1);break;
    default: break;
    }
}

bool LeaderboardMenu::Dispatch(LeaderboardAction action,const MauiEvent& event) {
    if (action==LeaderboardAction::Analog) Analog(event);
    else Button(event);
    return true;
}

void LeaderboardMenu::Update() {
    if (busy && updater.Complete() && pending) {
        first=selected=0;
        page=1;
        pending=false;
    }
}
} // namespace Moho