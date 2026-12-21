#include "../src/moho/PlatoonBlueprint.h"
#include "platoonbp_fixture.h"

namespace platoonbp {
using namespace Moho;
using namespace bptest;
static catalogtest::Rules spec;
void Setup(bool binary) {
    PLATOON_RegisterReflection();
    PLATOON_RegisterReflection();
    gpg::SER_RunHelpers();
    if (binary) return;
    Describe<RSquadMakeup>();
    Describe<std::vector<RSquadMakeup>>();
    Describe<RPlatoonBlueprint>();
}
std::string Apply(Environment& env) {
    RPlatoonBlueprint platoon("initial",&spec);
    auto ref=gpg::REF_MakeDynamic(&platoon);
    CheckObject(&platoon,gpg::RTYPE_Of<RPlatoonBlueprint>());
    bool ok=env.Apply(ref);
    platoon.PostLoad();
    return bpdata::U32(ok)+env.Snapshot(ref);
}
void Archive(int n) {
    Check(!RBlueprint::InstanceCount());
    catalogtest::Driver<RPlatoonBlueprint> driver;
    catalogtest::Run(driver,n,false,"platoon64.tmp");
}
void Finish() { Check(!RBlueprint::InstanceCount()); }
} // namespace platoonbp

int main(int argc,char** argv) { return platoonbp::Run(argc,argv); }
