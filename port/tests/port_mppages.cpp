#include "mppages_fixture.h"
#include "../src/moho/MultiplayerSummary.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/FrontendHosting.h"

namespace mppages {
using namespace Moho;
struct Native {
    Trial t;
    std::vector<std::string> names;
    std::map<std::string,ui::Element> widgets;
    ui::Scene scene;
    std::shared_ptr<GameSessionManager> manager;
    MultiplayerSummaryHost host;
    MultiplayerSummary menu{host};
    explicit Native(Trial state):t(state),names(t.Names()) {
        for (auto& key:names) {
            auto& e=widgets[key];
            e.name=key;
            scene.AddLayer(e);
        }
        for (int j=0;j<4;++j) widgets.at(tabs[j]).selectionIndex=j;
        host.controller=t.Pad();
        host.load=[&](const char*,const char*) { return &scene; };
        host.localize=Localize;
        host.color=Color;
        host.hasSession=t.Session();
        host.events=std::make_shared<FrontendSummaryState>();
        host.events->gameEnded=t.Ended();
        menu.Initialize();
        menu.current=t.Current();
        menu.stat=t.Stat();
        menu.tab=t.Tab();
        menu.categories.clear();
        for (auto* key:keys) menu.categories[key]=t.Page();
        for (U j=0;j<names.size();++j) {
            auto& e=widgets.at(names[j]);
            e.visible=t.Shown(j);
            e.style.color=defaultColor;
        }
        GSMGameData game;
        for (U j=0;j<t.Count();++j) {
            auto& p=menu.byArmy[j];
            p.counters=&menu.scores[j];
            if (t.Scored(j)) (*p.counters)["TotalScore"]=t.Points(j);
            p.slot=t.Slot(j);
            p.name=t.Name(j);
            p.team=t.Team(j);
            p.flag=t.Flag(j);
            p.faction=t.Icon(j);
            for (U page=1;page<=3;++page) for (U k=0;k<4;++k) if (t.HasStat(j,k))
                p.detail[page-1][keys[k]]=t.Value(j,k,page);
            menu.players.push_back(&p);
            (t.Won(j)?menu.winners:menu.losers).push_back(&p);
            if (t.HasSlot(j)) {
                GSMPlayerData data;
                data.mUnknown10=p.slot;
                data.mUnknown29=t.Faction(j);
                game.mPlayers.emplace(j,data);
            }
        }
        manager=GameSessionManager::Create(game,0);
        host.session=manager.get();
    }
    void Show() {
        if (t.overview) menu.ShowOverview();
        else menu.ShowDetails(t.Page());
    }
    void Scroll() { menu.stat=(t.Stat()+1)%4;menu.ShowStatistic(); }
    void Dump() {
        std::printf(" c%u",colors);
        if (t.overview) for (auto* p:menu.players)
            std::printf(" r%08x/%u",floats::Bits(p->score),U(p->counters->size()));
        for (U j=0;j<names.size();++j) {
            auto& e=widgets.at(names[j]);
            if (t.overview && e.style.fill!=0) std::printf(" f%u:%08x",j,floats::Bits(e.style.fill));
            Emit(j,e.visible!=t.Shown(j),e.style.color,e.style.text,e.style.textures[0]);
        }
    }
};
} // namespace mppages
int main(int argc,char** argv) {
    return mppages::Run<mppages::Native>(argc,argv);
}
