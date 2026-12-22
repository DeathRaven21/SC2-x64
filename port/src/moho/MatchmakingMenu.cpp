#include "MatchmakingMenu.h"
#include "Disk.h"

namespace Moho {
namespace {
constexpr auto alias="custom_game_options";
constexpr auto analog="SearchOptionsAnalogHandler";
constexpr auto button="SearchOptionsButtonHandler";
} // namespace

std::string MatchmakingMenu::Text(const char* key) const {
    return h.localize?h.localize("search_options",key):std::string{};
}

void MatchmakingMenu::Initialize() {
    active=false;
    if (!h.controller) return;
    flag218=flag21a=false;
    scene=h.load?h.load(alias,"frontend_matchmaking"):nullptr;
    if (!scene) return;
    auto find=[this](const char* name){return scene->Find(name);};
    title=find("label_title");
    options=find("g_options");
    matchInfo=find("g_matchinfo");
    search=find("g_searchgames");
    auto& mode=choices[0];
    mode.panel=find("g_mode");
    mode.group=find("rg_mode");
    mode.buttons[0]=find("rb_mode_asn");
    mode.buttons[1]=find("rb_mode_sup");
    mode.any=find("rb_mode_any");
    auto& faction=choices[1];
    faction.panel=find("g_faction");
    faction.group=find("rg_faction");
    faction.buttons[0]=find("rb_faction_uef");
    faction.buttons[1]=find("rb_faction_cyb");
    faction.buttons[2]=find("rb_faction_ill");
    faction.any=find("rb_faction_any");
    auto& type=choices[2];
    type.panel=find("g_maptype");
    type.group=find("rg_maptype");
    type.any=find("rb_maptype_any");
    type.buttons[0]=find("rb_maptype_1v1");
    type.buttons[1]=find("rb_maptype_2v2");
    type.buttons[2]=find("rb_maptype_3ffa");
    type.buttons[3]=find("rb_maptype_4ffa");
    infoLabel=find("matchinfo_label");
    status=find("matchstatus_label");
    help=find("searchgames_tooltip_label");
    players=find("g_players");
    teams[0]=find("team1_label");
    teams[1]=find("team2_label");
    for (int i=1;i<=4;++i) rows.Name(i)=find(("g_name_"+std::to_string(i)).c_str());
    for (int i=1;i<=4;++i) rows.Selection(i)=find(("p"+std::to_string(i)+"_selected").c_str());
    for (int i=1;i<=4;++i) if (auto* e=rows.Selection(i)) e->SetVisible(false);
    constexpr const char* names[]{"uef_","cyb_","ill_","none_"};
    for (int i=0;i<4;++i)
        rows.Background(i)=std::string("/textures/ui/common/360/hd/matchmaking/factionbg_")+names[i];
    accept=find("matchinfo_a");
    mode.marker=find("sel_mode");
    faction.marker=find("sel_faction");
    type.marker=find("sel_type");
    if (h.lua) {
        if (auto* files=h.files?h.files:DISK_GetFileSystem()) catalog.Scan(h.lua,*files);
    }
    initialized=true;
    Activate(false);
}

void MatchmakingMenu::ClearBindings() {
    if (h.unbind) {
        h.unbind(analog);
        h.unbind(button);
    }
}

void MatchmakingMenu::Shutdown() {
    if (!h.controller) return;
    ClearBindings();
    if (h.remove) h.remove(alias);
    // Retain the map lists across reloads. Control pointers are borrowed
    // from the scene and must be resolved again after removal.
    initialized=false;
    scene=nullptr;
    previous=nullptr;
    rows.names.clear();
    rows.selected.clear();
    for (auto& choice:choices) choice={};
    title=help=options=matchInfo=search=infoLabel=status=players=nullptr;
    teams[0]=teams[1]=accept=modeLabel=nullptr;
}

void MatchmakingMenu::ResetOptions() {
    options->SetVisible(true);
    search->SetVisible(true);
    matchInfo->SetVisible(false);
    players->SetVisible(false);
    status->style.text.clear();
    flag218=false;
    for (int i=0;i<3;++i) choices[i].marker->SetVisible(!i);
    h.ticks.SetFocus(choices[0].group);
    help->style.text=Text("help0");
    option=0;
    flag21a=false;
    auto ensure=[this](Choice& choice) {
        if (!ui::SceneRadio::Selected(*choice.group)) h.radio.Select(*choice.any,true);
    };
    ensure(choices[0]);
    modeLabel=scene->Find("rb_mode_asn_label");
    ensure(choices[1]);
    choices[2].panel->SetVisible(!ranked);
    if (!ranked) ensure(choices[2]);
    for (auto* label:teams) label->SetVisible(false);
}

void MatchmakingMenu::HighlightOption() {
    h.ticks.SetFocus(choices[option].group);
    for (auto& choice:choices) choice.marker->SetVisible(false);
    choices[option].marker->SetVisible(true);
}

void MatchmakingMenu::Activate(bool show) {
    if (!h.controller) return;
    if (!initialized) Initialize();
    if (!scene) return;
    active=show;
    if (show) {
        inbox.pending=false;
        h.ticks.navigation=true;
        if (h.frameUpdates) h.frameUpdates(true);
        previous=h.ticks.focus;
        ResetOptions();
        HighlightOption();
        h.transitions.SetVisible(*scene,true);
        title->style.text=Text(ranked?"rankedgame":"standardgame");
        if (h.bind) {
            h.bind(analog,MatchmakingAction::Analog);
            h.bind(button,MatchmakingAction::Button);
        }
        h.ticks.leftBlocked=true;
        return;
    }
    if (h.frameUpdates) h.frameUpdates(false);
    for (auto& choice:choices) {
        if (auto* old=ui::SceneRadio::Selected(*choice.group)) h.radio.Select(*old,false);
        h.radio.Select(*choice.any,true);
    }
    h.ticks.SetFocus(previous);
    previous=nullptr;
    h.transitions.SetVisible(*scene,false);
    ClearBindings();
}

void MatchmakingMenu::NextOption(bool forward) {
    if (!scene) return;
    if (ranked) option=option==0?1:0;
    else if (forward) option=option==2?0:option+1;
    else option=option==0?2:option-1;
    help->style.text=Text(("help"+std::to_string(option)).c_str());
    HighlightOption();
}

void MatchmakingMenu::HideSelection() {
    if (!scene) return;
    if (auto* e=rows.Selection(player)) e->SetVisible(false);
}

void MatchmakingMenu::SelectPlayer(const ui::Element& e) {
    if (!scene) return;
    if (e.visible) {
        HideSelection();
        player=e.selectionIndex;
        if (auto* mark=rows.Selection(player)) mark->SetVisible(true);
    }
    accept->SetVisible(e.visible);
}

bool MatchmakingMenu::Dispatch(MatchmakingAction action,const MauiEvent& event) {
    return action==MatchmakingAction::Analog || event.type==MET_JoystickButtonRelease;
}
} // namespace Moho