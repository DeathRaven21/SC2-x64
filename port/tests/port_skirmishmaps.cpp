#include "skirmishmaps_fixture.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SkirmishSetup.h"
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
        setup.Load(vm.Get(),Paths());
        if (lua_gettop(vm.Get())) std::abort();
        for (const auto* maps:{&setup.Maps(),&setup.OtherMaps()}) {
            std::printf("%u ",U(maps->size()));
            for (auto& m:*maps) {
                Header(m.id,m.name,m.scenario,m.save,m.mapshot,m.minimap,
                       m.width,m.height,m.pack,unsigned(m.starts.size()));
                for (auto& point:m.starts) Start(point.army,point.x,point.z);
            }
        }
    }
};
} // namespace skirmishmaps
int main(int argc,char** argv) { return skirmishmaps::Run<skirmishmaps::Native>(argc,argv); }
