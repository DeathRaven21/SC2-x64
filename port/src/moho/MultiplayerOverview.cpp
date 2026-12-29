#include "MultiplayerSummary.h"
#include "FrontendHosting.h"
#include "PostGameReport.h"
#include "UIStatusBar.h"
#include "gpg/Str.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
float Points(SummaryPlayer& row) {
    return row.counters?(*row.counters)["TotalScore"]:0.f;
}
} // namespace

void MultiplayerSummary::ShowOverview() {
    if (!scene) return;
    auto show=[](ui::Element* e,bool value) { if (e) e->SetVisible(value); };
    auto heading=[&](const char* key) {
        auto* title=Find(key);
        SetText(title,Localized("label_score"));
        show(title,true);
    };
    auto score=[&](SummaryPlayer& row,int index,float value,float highest) {
        ShowPlayer(row,index,"_");
        float ratio=highest>0.f?value/highest:0.f;
        if (auto* bar=Find(gpg::STR_Printf("p%d_score",index))) {
            if (host.controller) show(bar,true);
            ui::UIStatusBar state;
            state.SetValue(ratio);
            bar->style.fill=state.fill;
        }
        auto* number=Find(gpg::STR_Printf("p%d_score_val",index));
        SetText(number,ui::PostGameReport::FormatAmount(value>0.f?value:0.f));
    };
    if (!host.controller) {
        show(Find("g_summary"),true);
        for (auto* other:{"g_units","g_resources","g_research"}) show(Find(other),false);
        for (int i=1;i<15;++i) show(Find(gpg::STR_Printf("g_player%d",i)),false);
        // The first winning row is the scale for both columns on PC.
        float firstScore=!winners.empty() && winners.front()?Points(*winners.front()):0.f;
        heading("label_l_score");
        int i=1;
        for (auto* p:winners) if (p) score(*p,i++,Points(*p),firstScore);
        heading("label_r_score");
        i=8;
        for (auto* p:losers) if (p) score(*p,i++,Points(*p),firstScore);
        // Both headings use the same end-of-match flag, independent of focus.
        bool ended=host.events && host.events->gameEnded;
        show(Find("victory"),ended);
        show(Find("defeat"),ended);
        return;
    }
    for (auto* item:groups) show(item,false);
    float highest=0;
    for (auto* p:players) if (p) {
        p->score=gpg::LoadX87(Points(*p));
        if (p->score>highest) highest=p->score;
    }
    heading("label_stat_title");
    int i=1;
    for (auto* p:players) if (p) score(*p,i++,p->score,highest);
    for (auto* item:selected) show(item,false);
    if (current<selected.size()) show(selected[current],true);
}
} // namespace Moho
