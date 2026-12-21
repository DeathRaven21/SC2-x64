#include "../src/moho/ProjectileBlueprint.h"
#include "physicalbp_fixture.h"

namespace physicalbp {
using namespace Moho;
using namespace bptest;
void Setup(bool binary) {
    entitytest::Register();
    PROJECTILE_RegisterReflection();
    PROJECTILE_RegisterReflection();
    gpg::SER_RunHelpers();
    if (binary) return;
    Describe<RProjectileBlueprintDefense>();
    Describe<RProjectileBlueprintDisplay>();
    Describe<RProjectileBlueprintPhysics>();
    Describe<RProjectileBlueprint>();
    Describe<RPropBlueprintDisplay>();
    Describe<RPropBlueprintDefense>();
    Describe<RPropBlueprintEconomy>();
    Describe<RPropBlueprintPhysics>();
    Describe<RPropBlueprint>();
}
template<class T> std::string Load(Environment& env,int pass) {
    catalogtest::Rules rules;
    if (pass>=0 && pass%7==2) rules.replacement="/new/location/asset.bp";
    T data("initial",&rules);
    CheckObject(&data,gpg::RTYPE_Of<T>());
    auto ref=gpg::REF_MakeDynamic(&data);
    auto result=bpdata::U32(env.Apply(ref));
    entitytest::trace.clear();
    data.PostLoad(entitytest::host,entitytest::cache);
    result+=env.Snapshot(ref);
    if (pass>=0) {
        data.mStrategicIconName.Assign("/skip");
        data.PostLoad();
        result+=env.Snapshot(ref);
    }
    return result+bpdata::U32(rules.resolves)+rules.resolved+entitytest::trace;
}
std::string Apply(Environment& env,bool projectile,int pass) {
    return projectile ? Load<RProjectileBlueprint>(env,pass) : Load<RPropBlueprint>(env,pass);
}
void Archive(int n) {
    catalogtest::Driver<RProjectileBlueprint> projectile;
    catalogtest::Run(projectile,n,false,"projectile64.tmp");
    catalogtest::Driver<RPropBlueprint> prop;
    catalogtest::Run(prop,n,false,"prop64.tmp");
}
void Finish() { entitytest::Shutdown(); }
} // namespace physicalbp

int main(int argc,char** argv) { return physicalbp::Run(argc,argv); }
