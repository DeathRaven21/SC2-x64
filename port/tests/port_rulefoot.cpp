#include "rulefoot_fixture.h"
#include "../src/moho/FootprintBlueprint.h"
#include "../src/moho/LuaBinder.h"
#include "../src/moho/ScriptState.h"

namespace rulefoot {
using namespace Moho;
struct Fixture {
    SRuleFootprintsBlueprint rules;
    ScriptState vm;
    Fixture() {
        LuaInitGroups groups;
        CScrLuaBinder spec(groups.core,rules.Binding(),"<global>",nullptr,&rules);
        groups.core.Apply(vm.Get());
        std::printf("%s %s %s\n",spec.Category(),spec.Name(),spec.Help());
    }
    void Apply(const std::string& input) {
        if (vm.Run(input,"@fixture") || LuaStack(vm.Get()).Top()) std::abort();
    }
    void SetInput() { lua_setglobal(vm.Get(),"input"); }
    void Clear() { rules.mFootprints.clear(); }
    void Print() {
        for (auto& v:rules.mFootprints) {
            floats::Print(static_cast<const SFootprint&>(v));
            std::printf("%s.%d ",v.mName.c_str(),v.mIndex);
        }
    }
    int Find(const Data& q,const char*) {
        const auto* v=rules.Closest({q.x,q.z,q.caps,q.flags,q.slope,q.minimum,q.maximum});
        return v ? v->mIndex : -1;
    }
};
}
int main(int argc,char** argv) {
    return rulefoot::Run<rulefoot::Fixture>(argc,argv);
}
