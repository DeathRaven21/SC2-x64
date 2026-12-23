#include "Scoreboard.h"
#include "GameSessionManager.h"
#include "SCGameSessionServices.h"
#include "SessionLaunch.h"
#include "SimVectorInsert.h"
#include "UILabelLines.h"
#include "UIMap.h"
#include "UIStatusBar.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "gpg/Str.h"

namespace Moho::ui {
const UserFrameServices* Scoreboard::Frames() const { return host.session?host.session->frames:nullptr; }
const UserArmyContext* Scoreboard::Armies() const {
    if (host.armies) return host.armies;
    return host.session && host.session->world?&host.session->world->Player():nullptr;
}
GameSessionManager* Scoreboard::Manager() const {
    auto* frames=Frames();
    return frames && frames->start?frames->start->manager.get():nullptr;
}
GameSessionManager* Scoreboard::Current() const { return host.current?host.current():Manager(); }
bool Scoreboard::Campaign() const {
    auto* manager=Current();
    return manager && manager->IsCampaign();
}
bool Scoreboard::Multiplayer() const {
    auto* frames=Frames();
    return frames && frames->start && frames->start->restrictSpeed;
}
int Scoreboard::FocusArmy() const {
    if (host.focusArmy) return host.focusArmy();
    return host.session && host.session->world?int(host.session->world->FocusArmy()):-1;
}
ScoreboardPlayer* Scoreboard::Player(int army) const {
    auto it=byArmy.find(army);
    return it!=byArmy.end()?it->second:nullptr;
}

void Scoreboard::Image(Element* image,const char* path) const {
    if (image) image->style.image.SetTexture(*image,host.device,path,host.textures);
}
void Scoreboard::Label(Element* item,const std::string& text,bool truncate) const {
    if (!item) return;
    item->style.localize=false;
    if (!truncate || !host.measureText) {
        item->style.text=text;
        return;
    }
    LabelLines label;
    label.SetText(text,nullptr,true,int(unsigned(item->rect.x1)-unsigned(item->rect.x0)),
                  item->style.wrap,[&](const char* s) { return host.measureText(*item,s); });
    item->style.text=std::move(label.text);
}

void Scoreboard::Populate() {
    auto* bg=scene->Find("bg");
    std::size_t count=0;
    for (int index=0;index<int(rows.size());++index) {
        auto find=[&](const char* key) {
            return scene->Find(gpg::STR_Printf(key,index+1).c_str());
        };
        auto& row=rows[index];
        row.group=find("g_player%d");
        row.name=find("p%d_name");
        row.team=find("p%d_team");
        row.score=find("p%d_score");
        if (!row.name || !row.score || !row.team || !row.group) { row={};break; }
        row.ping=find("p%d_ping");
        row.sim=find("p%d_sim");
        row.mic=find("p%d_mic");
        if (pad) row.background=find("p%d_bg");
        row.micMuted=find("p%d_mic_muted");
        row.teamColor=find("p%d_teamcolor");
        row.faction=find("p%d_faction");
        row.group->SetVisible(false);
        ++count;
    }
    players.resize(count);
    for (int i=0;i<int(count);++i) {
        SimVectorInsert<4>(order,order.size(),&players[i]);                   // 0xc0af80, 0xc0baa0
        MapSlot<8>(byArmy,i)=order.back();
    }
    auto* data=Armies();
    int index=0;
    if (data) for (auto* army:data->armies) {
        if (index==int(count)) break;
        if (!army || army->mConstant.mCivilian) continue;
        auto& p=*order[index];
        p.score=0;
        p.name=army->mConstant.mPlayerName.c_str();
        auto faction=army->mVariable.mFaction;
        const char* name=faction==1?"cybran":faction==2?"illuminate":"uef";
        p.faction=gpg::STR_Printf(pad?"/textures/ui/common/360/hd/skirmish/faction_%s.dds":
                                     "/textures/ui/common/pc/frontend/skirmish/faction_%s.dds",name);
        Display(rows[index],p,true);
        ++index;
    }
    if (!pad && bg) {
        unsigned n=data?unsigned(data->armies.size()):0;
        bg->rect.y1=int(unsigned(bg->rect.y1)+30*n-229);
    }
    card=pad?scene->Find("a_view_gamercard"):nullptr;
}

void Scoreboard::Display(ScoreboardRow& row,ScoreboardPlayer& p,bool initial) {
    if (initial || row.army!=p.army) {
        Label(row.name,p.name,true);
        row.army=p.army;
    }
    Label(row.team,p.team>=0?std::to_string(p.team):" ");
    auto focus=FocusArmy();
    bool local=initial?focus==int(&row-rows.data()):focus>=0 && p.army==focus;
    if (row.score) {
        auto& style=row.score->style;
        style.textures[0]=local?(pad?"/textures/ui/common/360/hd/common/status_score_player.dds":
                                      "/textures/ui/common/pc/ingame/scoreboard/status_score_player.dds"):
                                  (pad?"/textures/ui/common/360/hd/common/status_score.dds":
                                       "/textures/ui/common/pc/ingame/scoreboard/status_score.dds");
        UIStatusBar::Refresh(*row.score,host.device,host.textures);
        int top=order.empty()?0:order.front()->score;
        UIStatusBar bar;
        bar.SetValue(!initial && top && p.score>=0?float(p.score)/float(top):0.f);
        style.fill=bar.fill;
    }
    if (initial) {
        if (row.teamColor) row.teamColor->SetVisible(false);
    } else Image(row.teamColor,p.flag.c_str());
    row.player=&p;
    if (row.group) row.group->SetVisible(true);
    // 0xc0a48b shows all descendants first. The two voice flags are
    // applied afterward at 0xc0a4bf and 0xc0a4f2.
    if (!initial && row.mic) row.mic->SetVisible(p.mic);
    if (row.micMuted) row.micMuted->SetVisible(p.muted);
    Image(row.faction,p.faction.c_str());
    if (!initial && row.ping && row.sim) {
        row.ping->SetVisible(Multiplayer());
        row.sim->SetVisible(Multiplayer());
    }
}

void Scoreboard::Refresh() {
    if (!Frames() || order.empty()) return;
    SortScoreboard(order);
    auto* data=Armies();
    if (!data) return;
    for (std::size_t i=0;i<order.size() && i<data->armies.size();++i) {
        auto& player=*order[i];
        MapSlot<8>(byArmy,player.army)=&player;
        Display(rows[i],player,false);
    }
}

void Scoreboard::Card(int lowest) {
    if (!card) return;
    auto* p=unsigned(selected)<rows.size()?rows[selected].player:nullptr;
    card->SetVisible(Multiplayer() && p && p->player>=lowest);
}

void Scoreboard::SetScore(int army,int value) {
    if (!scene || Campaign() || unsigned(army)>=order.size()) return;
    auto* player=Player(army);
    if (!player || player->score==value) return;
    player->score=value;
    Refresh();
    if (pad) Card(0);
}
} // namespace Moho::ui
