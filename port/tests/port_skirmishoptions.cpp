#include "skirmishoptions_fixture.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SkirmishSetup.h"
extern "C" {
#include <lua.h>
}

namespace skirmishoptions {
struct Native {
    Moho::ScriptState vm;
    Moho::SkirmishSetup setup;
    void Script(const std::string& code) { if (vm.Run(code,"@lobby")) std::abort(); }
    void Read() {
        setup.Load(vm.Get(),{});
        if (lua_gettop(vm.Get())) std::abort();
        auto& options=setup.AI();
        std::printf("%zu %zu ",options.size(),options.size());
        for (auto& option:options) std::printf("%s|",option.name.c_str());
        for (unsigned i=0;i<9;++i) {
            auto search=std::string(i==8?"style":"Style")+std::to_string(i%8);
            std::printf("%s:%d:%s|",setup.AIKey(i).c_str(),setup.AIIndex(search),
                        setup.AIName(search).c_str());
        }
    }
};
} // namespace skirmishoptions

int main(int argc,char** argv) { return skirmishoptions::Run<skirmishoptions::Native>(argc,argv); }
