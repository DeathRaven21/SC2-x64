#include "LeaderboardCatalog.h"
#include "mapboards_fixture.h"

namespace mapboards {
using namespace Moho;
struct Native {
    LeaderboardService service;
    LeaderboardCatalog catalog{service};
    LeaderboardCatalog::Table& selected=catalog.tables[Group()];
    std::vector<SkirmishSetup::Map> maps;
    Native() {
        service.find=[](const char* name,U order,U display) {
            Search(name,order,display);
            return 0;
        };
        maps.resize(Maps());
        for (U i=0;i<Maps();++i) maps[i].id=Id(i);
    }
    void LoadMaps() {
        catalog.RequestMaps([this](bool a,bool b) -> const auto& { Load(a,b);return maps; });
        Check(catalog.mapsRequested);
    }
    bool Add(U i) {
        return catalog.Add(selected,keys[i],LeaderboardInfo(keys[i]));
    }
    void Show() {
        Check(!catalog.Find(selected,keys[24]));
        if (!selected.empty()) {
            Check(catalog.Find(selected,selected.begin()->first)==selected.begin()->second.get());
            auto last=std::prev(selected.end());
            Check(catalog.Find(selected,last->first)==last->second.get());
        }
        const bool all=catalog.RefreshReady();
        Check(all==catalog.ready);
        State(U(catalog.tables.back().size()),U(selected.size()),all,catalog.Ready(selected));
    }
    void Mark(U i) {
        auto* actor=catalog.Find(selected,keys[i]);
        Check(actor && !std::strcmp(actor->Name(),keys[i]));
        actor->Scores(0,0);
    }
    void Erase(U first,U last) {
        auto next=selected.erase(selected.find(keys[first]),selected.find(keys[last]));
        Check(last==24?next==selected.end():next!=selected.end() && next->first==keys[last]);
    }
    void CompleteMap(U i) {
        auto* actor=catalog.Find(catalog.tables.back(),maps[i].id.c_str());
        Check(actor && actor->Name()=="Uni_"+Id(i));
        std::string copy=maps[i].id;
        Check(!catalog.Find(catalog.tables.back(),copy.c_str()));
        actor->Scores(0,0);
    }
    void Clear() { selected.clear();catalog.tables.back().clear(); }
};
} // namespace mapboards
int main(int argc,char** argv) { return mapboards::Run<mapboards::Native>(argc,argv); }
