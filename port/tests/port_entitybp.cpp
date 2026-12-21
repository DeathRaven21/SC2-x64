#include "entitybp_fixture.h"

namespace entitybp {
using namespace entitytest;
struct Spec final : ISpec {
    int ordinal=0;
    int NextBlueprintOrdinal() override { return ++ordinal; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
} spec;
struct TestEntity final : REntityBlueprint {
    using REntityBlueprint::REntityBlueprint;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REntityBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};
void Setup(bool binary) {
    entitytest::Register();
    if (!binary) Describe<REntityBlueprint>();
}
void Finish() { entitytest::Shutdown(); }
std::string Test(Environment& env,bool exercise) {
    TestEntity data("entity_default",&spec);
    Check(!data.Query10() && !data.AsUnit());
    gpg::RRef ref{&data,type};
    auto result=bpdata::U32(env.Apply(ref));
    trace.clear();
    auto inspect=[&]() {
        for (auto& icon:data.mStrategicIcons) trace+=icon ? icon->Name()+";" : "-;";
    };
    data.PostLoad(host,cache);
    inspect();
    result+=env.Snapshot(ref);
    if (exercise) {
        data.PostLoad(host,cache);
        inspect();
        data.mStrategicIconName.Assign("/preserve");
        data.PostLoad();
        inspect();
        data.mStrategicIconName.Assign("other");
        data.PostLoad(host,cache);
        inspect();
    }
    return result+trace;
}

}
int main(int argc,char** argv) { return entitybp::Run(argc,argv); }
