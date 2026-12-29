#include "MultiplayerSummary.h"
#include "GameSessionManager.h"
#include "GameSort.h"
#include "PostGameReport.h"
#include "SimVectorCount.h"
#include "UISceneDraw.h"
#include "UISceneLabel.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstdlib>

namespace Moho {
namespace {
void Show(ui::Element* e,bool visible) { if (e) e->SetVisible(visible); }
int DisplayValue(const ui::Element& e) { return std::atoi(e.style.text.c_str()); }
bool Higher(const ui::Element* a,const ui::Element* b) {                       // 0xca9c20
    return a && b && !a->style.text.empty() && !b->style.text.empty() && DisplayValue(*a)>DisplayValue(*b);
}
} // namespace

void SortSummaryColumn(std::vector<ui::Element*>& rows,int budget) {
    GameSort(rows.begin(),rows.end(),budget,Higher);
}

ui::Element* MultiplayerSummary::Find(const std::string& key) const {
    return scene?scene->Find(key.c_str()):nullptr;
}

std::string MultiplayerSummary::Localized(const std::string& key) const {
    return host.localize?host.localize("Summary_Menu",key.c_str()):key;
}

void MultiplayerSummary::Image(ui::Element* e,const std::string& path) {
    if (e) e->style.image.SetTexture(*e,host.avatar.device,path.c_str(),host.avatar.textures);
}

void MultiplayerSummary::ShowPlayer(SummaryPlayer& p,int i,const std::string& separator) {
    auto prefix="p"+std::to_string(i)+separator;
    Show(Find("g"+separator+"player"+std::to_string(i)),true);
    auto* flag=Find(prefix+"teamcolor");
    Image(flag,p.flag);
    Show(flag,true);
    auto* faction=Find(prefix+"faction");
    Image(faction,p.faction);
    Show(flag,true); // 0xca85fc repeats the team color control after the faction image assignment.
    Show(Find(prefix+"mic"),false);
    Show(Find(prefix+(host.controller?"micmuted":"mic_muted")),false);
    auto* label=Find(prefix+"name");
    SetText(label,p.name.c_str());
    if (label && host.painter) {
        ui::SceneLabel layout;
        if (host.painter->Layout(*label,layout,true)) label->style.text=std::move(layout.text);
    }
    Show(label,true);
    if (host.controller) {
        Show(Find(prefix+"medal"),std::find(winners.begin(),winners.end(),&p)!=winners.end());
    } else if (host.hasSession) {
        GSMGameData game;
        if (ReadGame(game))
            if (auto* data=GameSessionManager::FindPlayer(game,p.slot))
                host.avatar.Apply(Find(prefix+"avatar"),*data);
    }
    SetText(Find(prefix+"team"),p.team==-1?" ":std::to_string(p.team));
}

void MultiplayerSummary::Statistic(const SummaryPlayer& p,int page,int position) {
    if (page<1 || page>3 || stat<0) return;
    const auto& details=p.detail[page-1];
    if (std::size_t(stat)>=details.size()) return;
    auto entry=std::next(details.begin(),stat);
    SetText(Find("label_stat_title"),Localized(entry->first));
    SetText(Find(gpg::STR_Printf("p%d_stat1",position)),ui::PostGameReport::FormatAmount(entry->second));
}

void MultiplayerSummary::ShowStatistic() {
    if (tab>=tabs.size() || !tabs[tab]) return;
    int i=1;
    for (auto* p:players) {
        int page=tabs[tab]->selectionIndex;
        if (!page) break;
        if (p) Statistic(*p,page,i);
        ++i;
    }
}

void MultiplayerSummary::ShowDetails(int page) {
    if (!scene || page<1 || page>3) return;
    static constexpr const char* names[]{"g_summary","g_units","g_resources","g_research"};
    static constexpr const char* sections[]{"_","_un_","_re_","_ra_"};
    std::string separator=host.controller?"_":sections[page];
    if (host.controller) {
        for (auto* group:groups) Show(group,false);
    } else {
        for (auto* name:names) Show(Find(name),false);
        Show(Find(names[page]),true);
        for (int i=1;i<=8;++i) Show(Find("g"+separator+"player"+std::to_string(i)),false);
        int n=1;
        for (const auto& [key,value]:categories)
            if (value==page) SetText(Find("label"+separator+std::to_string(n++)),Localized(key));
    }
    std::map<std::string,std::vector<ui::Element*>> columns;
    int row=0;
    for (auto* p:players) {
        ++row;
        if (!p) continue;
        ShowPlayer(*p,row,separator);
        if (host.controller) {
            Show(Find(gpg::STR_Printf("p%d_score",row)),false);
            Statistic(*p,page,row);
            if (auto* item=Find(gpg::STR_Printf("p%d_stat1",row))) item->style.color=0xffffffff;
            continue;
        }
        auto data=p->detail[page-1];
        int n=1;
        for (const auto& [key,value]:categories) if (value==page) {
            auto* label=Find("p"+std::to_string(row)+separator+std::to_string(n++));
            if (!label) continue;
            SetText(label,ui::PostGameReport::FormatAmount(data[key]));
            label->style.color=0xffffffff;
            auto& column=columns[key];
            if (column.size()==column.capacity())
                column.reserve(SimVectorAppendCapacity<4>(column.size()));
            column.push_back(label);
        }
    }
    if (host.controller) {
        for (auto* item:selected) Show(item,false);
        if (current<selected.size()) Show(selected[current],true);
        return;
    }
    auto top=[&] {
        if (host.color) return host.color("top_score_color");
        return host.painter?host.painter->Color("top_score_color",0xffffffff):0xffffffffu;
    };
    for (auto& [key,column]:columns) {
        SortSummaryColumn(column,int(column.size()));
        column.front()->style.color=top();
        int best=DisplayValue(*column.front());
        for (auto* label:column)
            if (!label->style.text.empty() && DisplayValue(*label)==best)
                label->style.color=top();
    }
}
} // namespace Moho
