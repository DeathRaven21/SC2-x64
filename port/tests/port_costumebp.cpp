#include "costumebp_fixture.h"
#include "../src/moho/CostumeBlueprint.h"

namespace costumebp {
using namespace bptest;
using namespace Moho;
void Setup() {
    COSTUME_RegisterReflection();
    COSTUME_RegisterReflection();
    gpg::SER_RunHelpers();
    Describe<REntityCostumeOrnamentBlueprint>();
    Describe<REntityCostumeBlueprint>();
    Describe<REntityCostumeSetEntryBlueprint>();
    Describe<REntityCostumeSetBlueprint>();
    Describe<std::vector<REntityCostumeOrnamentBlueprint>>();
    Describe<std::vector<REntityCostumeSetEntryBlueprint>>();
}
template<class T> static std::string Record(Environment& env) {
    static catalogtest::Rules spec;
    T data("initial",&spec);
    CheckObject(&data,gpg::RTYPE_Of<T>());
    auto ref=gpg::REF_MakeDynamic(&data);
    auto ok=env.Apply(ref);
    data.PostLoad();
    auto result=bpdata::U32(ok)+env.Snapshot(ref);
    if constexpr (std::is_same_v<T,REntityCostumeBlueprint>)
        for (auto* key:keys) result+=char(data.HasCategory(key));
    return result;
}
std::string Apply(Environment& env,bool set) {
    return set ? Record<REntityCostumeSetBlueprint>(env) : Record<REntityCostumeBlueprint>(env);
}
void Archive(int n) {
    catalogtest::Driver<REntityCostumeBlueprint> costumes;
    catalogtest::Driver<REntityCostumeSetBlueprint> sets;
    catalogtest::Run(costumes,n,false,"costumebp64.tmp");
    catalogtest::Run(sets,n,false,"costumebp64.tmp");
}
void Finish() { Check(!RBlueprint::InstanceCount()); }
}
int main(int argc,char** argv) { return costumebp::Run(argc,argv); }
