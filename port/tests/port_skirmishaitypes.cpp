#include "skirmishaitypes_fixture.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SkirmishMenu.h"
extern "C" {
#include <lua.h>
}

namespace skirmishaitypes {
struct Native {
    Moho::ScriptState vm;
    Moho::SkirmishSetup cached;
    Moho::SkirmishMenuHost host;
    void Script(const std::string& code) { if (vm.Run(code,"@types")) std::abort(); }
    void Init() {
        // A detached menu can still read the last complete catalog.
        Script("setup(1)");
        cached.Load(vm.Get(),{},Moho::SkirmishSetup::MatchPools{});
        host.catalog=&cached;
        auto types=host.AITypes();
        if (types.Length()!=1 || types.Count()!=1 || types.Key(0)!="Style4" ||
            types.Index("Style4")!=0 || types.Index("style4")!=-1 ||
            types.Name("Style4")!="Choice 4 for row 1 and match 1" ||
            types.Names()!=std::vector<std::string>{types.Name("Style4")}) std::abort();
        types.catalog=nullptr;
        if (types.Length() || types.Count() || !types.Key(0).empty() || types.Index("")!=-1 ||
            !types.Name("").empty() || !types.Names().empty()) std::abort();
        host.lua=vm.Get();
    }
    void Fail(bool) {}
    unsigned Length() { return host.AITypes().Length(); }
    unsigned Count() { return host.AITypes().Count(); }
    auto Names() { return host.AITypes().Names(); }
    auto Key(unsigned index) { return host.AITypes().Key(index); }
    auto Index(const std::string& key) { return host.AITypes().Index(key); }
    auto Name(const std::string& key) { return host.AITypes().Name(key); }
    void Check() { if (lua_gettop(vm.Get())) std::abort(); }
};
} // namespace skirmishaitypes
int main(int argc,char** argv) { return skirmishaitypes::Run<skirmishaitypes::Native>(argc,argv); }
