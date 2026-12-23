#include "../src/moho/SkirmishSetup.h"
#include "../src/moho/StockGameData.h"
#include <cstring>
#include <cstdio>
#include <stdexcept>

namespace {
void Require(bool value,const char* message) {
    if (!value) throw std::runtime_error(message);
}
void Check() {
    Moho::SkirmishSetup setup;
    setup.Load();
    std::printf("maps %zu other %zu factions %zu AI %zu options %zu\n",setup.Maps().size(),
                setup.OtherMaps().size(),setup.Factions().size(),setup.AI().size(),setup.Options().size());
    for (auto& option:setup.Options())
        std::printf("%u %s %s\n",option.index,option.key.c_str(),option.values[option.initial].key.c_str());
    for (auto& m:setup.Maps()) {
        std::printf("map %s %d %d %zu %s\n",m.id.c_str(),m.width,m.height,m.starts.size(),m.name.c_str());
        Require(m.pack>=0 && m.pack<=3 && setup.FindMap(m.id)==&m,"catalog membership");
        Require(!m.starts.empty() && m.starts.size()<=8,"map player count");
        for (size_t i=0;i<m.starts.size();++i) {
            auto& s=m.starts[i];
            Require(s.army=="ARMY_"+std::to_string(i+1) && s.x>0 && s.x<m.width && s.z>0 && s.z<m.height,
                    "start point");
        }
    }
    for (auto& m:setup.OtherMaps()) {
        Require(m.pack && !setup.FindMap(m.id),"unexpected pack access");
        std::printf("pack %d %s %d %zu\n",m.pack,m.id.c_str(),m.width,m.starts.size());
    }
    Require(setup.Maps().size()==26 && setup.OtherMaps().empty(),"base game map count");
    unsigned totals[2]{};
    for (auto& m:setup.Maps())
        for (unsigned i=0;i<2;++i) totals[i]+=m.inPool[i];
    Require(totals[0]==8 && totals[1]==15,"PC ranked and unranked pool sizes");
    for (auto id:{"002","006","102","103","105","301","302","303"}) {
        auto* map=setup.FindMap(std::string("SC2_MP_")+id);
        Require(map && map->inPool[0] && map->inPool[1],"season 02 map");
    }
    for (auto id:{"003","004","005","007","101","201","203"}) {
        auto* map=setup.FindMap(std::string("SC2_MP_")+id);
        Require(map && !map->inPool[0] && map->inPool[1],"unranked launch map");
    }
    auto* large=setup.FindMap("SC2_MP_304");
    auto* small=setup.FindMap("SC2_MP_304_1K");
    Require(large && large->width==2048 && large->starts.size()==8 &&
            small && small->width==1024 && small->starts.size()==4,"Iskellian Coast variants");
    auto* first=setup.FindMap("SC2_MP_001");
    Require(first && first->width==1024 && first->starts.size()==8,"first map");
    Require(first->starts[0].x==669 && first->starts[0].z==345,"Seton's first spawn");
    Require(setup.AI().size()==5 && setup.Factions().size()==4 && setup.Options().size()==9,"choices");
    const char* sides[]={"faction_uef","faction_cybran","faction_illuminate","faction_random"};
    for (size_t i=0;i<setup.Factions().size();++i)
        Require(setup.Factions()[i].key==sides[i] && !setup.Factions()[i].name.empty(),"faction order");
    const char* ai[]={"Easy","Normal","Hard","Cheat","Custom"};
    for (unsigned i=0;i<setup.AI().size();++i) {
        Require(setup.AIIndex(ai[i])==int(i) && setup.AIKey(i)==ai[i],"AI key");
        Require(setup.AIName(ai[i])==setup.AI()[i].name && !setup.AIName(ai[i]).empty(),"AI name");
    }
    Moho::SkirmishSetup::Settings expected{
        {"Victory","demoralization"},{"TeamSpawn","random"},{"UnitCap","500"},{"NoRushOption","Off"},
        {"FogOfWar","explored"},{"GameSpeed","normal"},{"CheatsEnabled","false"},{"Observers","Allowed"},
        {"PrebuiltUnits","Off"}
    };
    Require(setup.Defaults()==expected,"PC defaults");
    const char* keys[]={"Victory","TeamSpawn","UnitCap","NoRushOption","FogOfWar",
                        "GameSpeed","CheatsEnabled","Observers","PrebuiltUnits"};
    for (size_t i=0;i<setup.Options().size();++i) {
        auto& option=setup.Options()[i];
        Require(option.index==i+1 && option.key==keys[i],"PC option order");
        for (auto& value:option.values)
            Require(!value.key.empty() && !value.name.empty(),"PC option value");
    }
}
} // namespace

int main(int argc,char** argv) {
    using namespace Moho;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        if (argc==3 && !std::strcmp(argv[1],"--game")) {
            StockGameData files(argv[2]);
            std::printf("PC file index %u packages %u entries\n",files.Packages(),files.Entries());
            Check();
            return 0;
        }
        Require(argc==1,"Expected no arguments or --game <directory>");
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        DISK_GetFileSystem()->AddSearchPath("lua.old","/",false);
        Check();
        DISK_SetFileSystem(nullptr);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stock setup failed: %s\n",e.what());
        return 1;
    }
}
