#include "customainames_fixture.h"
#include "../src/moho/CustomAINames.h"
#include "../src/moho/CustomAIOptions.h"
#include "../src/moho/ScriptState.h"
#include <optional>
extern "C" {
#include <lua.h>
}

namespace customainames {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    ScriptState vm;
    std::optional<PlayerNames> manager;
    Native() { Script(setup); }
    void Script(const std::string& text) { Check(!vm.Run(text,"@names") && !lua_gettop(vm.Get())); }
    void Start(U) { manager.emplace(); }
    void Load() { manager->Load(vm.Get());Check(!lua_gettop(vm.Get())); }
    std::string Pick(int id) { return manager->Pick(id,Draw); }
    void Release(int id,const std::string& name) { manager->Release(id,name); }
    void Assign(U target,U source) { manager->Group(int(target))=manager->Group(int(source)); }
    U Size() const { return U(manager->names.size()); }
    void Insert(U key,U from,U hint) {
        auto& flags=manager->Group(int(from));
        auto& names=manager->names;
        auto pos=std::next(names.begin(),hint==0?0:hint==1?Size():Size()/2);
        auto it=names.emplace_hint(pos,int(key),flags);
        Check(U(it->first)==key);
    }
    void Erase(U start,U end) {
        auto& names=manager->names;
        auto pos=names.erase(std::next(names.begin(),start),std::next(names.begin(),end));
        std::printf(" next%08x",pos==names.end()?~0u:U(pos->first));
    }
    void Dump() {
        for (auto& [key,flags]:manager->names) {
            Group(U(key),U(flags.size()));
            for (auto& [text,used]:flags) Name(text,used);
        }
    }
    void Stop(U) { manager.reset(); }
};
} // namespace customainames

int main(int argc,char** argv) {
    int result=customainames::Run<customainames::Native>(argc,argv);
    try {
        Moho::UICustomAI::CheckMapSize<16>(0xffffffeu);
        customainames::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}