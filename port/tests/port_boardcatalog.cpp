#include "LeaderboardCatalog.h"
#include "boardcatalog_fixture.h"

namespace boardcatalog {
using namespace Moho;
static LeaderboardService Host() {
    LeaderboardService service;
    service.find=[](const char* name,U order,U display) {
        Search(name,order,display);
        return 0;
    };
    return service;
}
struct Native {
    LeaderboardService service=Host();
    std::vector<SkirmishSetup::Map> maps;
    LeaderboardCatalog::LoadMaps load=[this](bool a,bool b) -> const auto& {
        Load(a,b);
        return maps;
    };
    LeaderboardCatalog catalog{service,Enabled(),load,Language()};
    Native() {
        maps.resize(Maps());
        for (U i=0;i<Maps();++i) maps[i].id=MapName(i);
    }
    void RequestMaps() { catalog.RequestMaps(load); }
    void RequestAll(bool active) { catalog.RequestAll(active,load,Language()); }
    void Clear() { catalog.Clear(); }
    void Show() {
        for (auto& table:catalog.tables) {
            std::vector<std::string> names;
            for (auto& it:table) {
                Check(!it.second->Ready());
                names.push_back(std::string(it.first)+"="+it.second->Name());
            }
            Table(names);
        }
        bool previous=catalog.ready;
        auto ready=catalog.RefreshReady();
        State(previous,catalog.mapsRequested,ready);
    }
};
} // namespace boardcatalog
int main(int argc,char** argv) { return boardcatalog::Run<boardcatalog::Native>(argc,argv); }
