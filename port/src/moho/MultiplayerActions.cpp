#include "MultiplayerSummary.h"
#include "GameSessionManager.h"
#include "UISceneNavigation.h"
#include <algorithm>
#include <cstdlib>

namespace Moho {
void MultiplayerSummary::Switch(ui::Element& item) {
    category=item.selectionIndex;
    if (auto* buttons=scene?scene->Find("rg_navbtns"):nullptr) host.radio.Changed(*buttons,item);
    if (category<0 || category>3) return;
    if (!category) statCount=1;
    else if (!players.empty() && players[0]) {
        auto& detail=players[0]->detail[category-1];
        if (!detail.empty()) statCount=int(detail.size());
    }
    if (host.showCategory) host.showCategory(category);
    else if (category) ShowDetails(category);
    else ShowOverview();
}

void MultiplayerSummary::MoveTab(bool next) {
    if (next) tab=std::min(tab+1,3u);
    else if (tab) --tab;
    stat=0;
    auto* item=tabs[tab];
    if (!item) return;
    host.radio.Select(*item,true);
    if (auto* selected=tabs[tab]) Switch(*selected);
}

void MultiplayerSummary::MoveStat(bool next) {
    if (next) stat=std::min(stat+1,statCount-1);
    else stat=std::max(0,stat-1);
    if (host.showStatistic) host.showStatistic();
    else ShowStatistic();
}

void MultiplayerSummary::MovePlayer(ui::Element* item) {
    if (!item || current>=selected.size()) return;
    auto* old=selected[current];
    if (old) old->SetVisible(true);
    int index=item->selectionIndex;
    if (index<1 || index>4) return;
    if (old) old->SetVisible(false);
    current=unsigned(index-1);
    if (auto* mark=selected[current]) mark->SetVisible(true);
    bool present=profiles[current];
    if (prompt) prompt->SetVisible(present && host.hasSession && host.pauseBlocked);
}

void MultiplayerSummary::ViewPlayer(int row) {
    if (row<0) return;
    unsigned index=unsigned(row<7?row:row-7);
    // Both PC branches test the losing team's length, even when the row
    // is then indexed in the winners. Do not read past the other vector.
    const auto& side=row<7?winners:losers;
    if (index>=losers.size() || index>=side.size() || !side[index]) return;
    GSMGameData game;
    if (!ReadGame(game)) return;
    auto* player=GameSessionManager::FindPlayer(game,side[index]->slot);
    if (player && player->mUnknown2A && host.profile) host.profile(player->mId);
}

void MultiplayerSummary::Analog(const MauiEvent& event) {
    if (event.type!=MET_JoystickAnalogMotion || event.axis!=EMJA_LeftThumbstick) return;
    if (host.navigation) *host.navigation=true;
    int x=std::abs(int(event.joystickX)),y=std::abs(int(event.joystickY));
    if (y<0x1ea9 && x>0x1ea9) MoveStat(event.joystickX>=0);
    else if (x<0x1ea9 && y>0x1ea9)
        MovePlayer(ui::Navigate(SelectedGroup(),14,event.sampleX,event.sampleY,90.f,2,false));
}

void MultiplayerSummary::Button(const MauiEvent& event) {
    if (event.type!=MET_JoystickButtonRelease) return;
    switch (event.button) {
    case EMJB_DPadLeft:  MoveStat(false);break;
    case EMJB_DPadRight: MoveStat(true);break;
    case EMJB_DPadUp:
    case EMJB_DPadDown:
        MovePlayer(ui::Navigate(SelectedGroup(),14,event.sampleX,event.sampleY,90.f,2,false));
        break;
    case EMJB_B: Quit();break;
    case EMJB_LeftShoulder:  MoveTab(false);break;
    case EMJB_RightShoulder: MoveTab(true);break;
    default:break;
    }
}

void MultiplayerSummary::Quit() {
    if (host.activate) host.activate(false);
    else Activate(false);
    if (host.requestExit) host.requestExit(7,false);
}

bool MultiplayerSummary::Dispatch(SummaryAction action,ui::Element* source,const MauiEvent& event) {
    switch (action) {
    case SummaryAction::QuitToMenu: Quit();break;
    case SummaryAction::ViewLeaderboard: break;
    case SummaryAction::SaveReplay:
        if (host.replayMenu) host.replayMenu(0,true);
        if (host.hasSession && !host.pauseBlocked && host.pause) host.pause();
        break;
    case SummaryAction::SwitchCategory:
        if (source) Switch(*source);
        break;
    case SummaryAction::SubmitChat:
        if ((event.keyCode==13 || event.type==MET_ButtonRelease) && host.submitChat) host.submitChat();
        break;
    case SummaryAction::SelectPlayer:
        if (event.keyCode==1 && source) ViewPlayer(source->selectionIndex);
        break;
    case SummaryAction::Analog:
        if (source && Visible()) Analog(event);
        break;
    case SummaryAction::Button:
        if (source && Visible()) Button(event);
        break;
    }
    return true;
}
} // namespace Moho
