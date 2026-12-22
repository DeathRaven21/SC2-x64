#include "skirmishmaps_fixture.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SkirmishSetup.h"
#include "../src/moho/SharedRandom.h"
extern "C" {
#include <lua.h>
}

namespace skirmishmaps {
struct Native {
    Moho::ScriptState vm;
    Moho::SkirmishSetup setup;
    void Script(const std::string& script) {
        if (vm.Run(script,"@skirmish")) std::abort();
    }
    void Read() {
        Moho::SkirmishSetup::MatchPools pools;
        for (U n=1;n<=7;++n)
            for (U pool=0;pool<2;++pool)
                if (Eligible(n,pool)) pools.ids[pool].insert("arena_"+std::to_string(n));
        setup.Load(vm.Get(),Paths(),pools);
        if (lua_gettop(vm.Get())) std::abort();
        for (const auto* maps:{&setup.Maps(),&setup.OtherMaps()}) {
            std::printf("%u ",U(maps->size()));
            for (auto& m:*maps) {
                Header(m.id,m.name,m.scenario,m.save,m.mapshot,m.minimap,
                       m.width,m.height,m.pack,unsigned(m.starts.size()));
                for (auto& point:m.starts) Start(point.army,point.x,point.z);
                std::printf("%d%d ",m.inPool[0],m.inPool[1]);
            }
        }
    }
    void Empty() {
        if (setup.LastScenario("") || setup.LastScenario("arena_1")) std::abort();
        Moho::SharedRandom random(0,RandomSeed());
        Moho::SkirmishSetup::Map map;
        if (setup.RandomMap(0,map,random)) std::abort();
    }
    void Select() {
        auto* previous=setup.LastScenario(Previous());
        if (!previous) std::abort();
        std::printf("last=%s ",previous->id.c_str());
        Moho::SharedRandom random(0,RandomSeed());
        Moho::SkirmishSetup::Map map;
        for (auto pool:{0u,1u,2u,3u,~0u,2u,1u}) {
            bool ok=setup.RandomMap(pool,map,random);
            std::printf("pick=%d %s %d %d%d %zu ",ok,map.id.c_str(),map.pack,
                        map.inPool[0],map.inPool[1],map.starts.size());
            for (auto& point:map.starts) Start(point.army,point.x,point.z);
            if (ok) map.starts.front().army="retained";
        }
        std::printf("%u",random.Next());
    }
};
} // namespace skirmishmaps
int main(int argc,char** argv) { return skirmishmaps::Run<skirmishmaps::Native>(argc,argv); }
