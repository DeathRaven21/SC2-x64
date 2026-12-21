#include "vendorbp_fixture.h"
#include "../src/moho/VendorBlueprint.h"

namespace vendorbp {
using namespace bptest;
using namespace Moho;
void Setup() {
    VENDOR_RegisterReflection();
    VENDOR_RegisterReflection();
    gpg::SER_RunHelpers();
    Describe<RVendorCostumeItemBlueprint>();
    Describe<RVendorWeaponItemBlueprint>();
    Describe<RVendorBlueprint>();
}
template<class T> static std::string Record(Environment& env) {
    static catalogtest::Rules rules;
    T data("initial",&rules);
    CheckObject(&data,gpg::RTYPE_Of<T>());
    auto ref=gpg::REF_MakeDynamic(&data);
    auto ok=env.Apply(ref);
    data.PostLoad();
    return bpdata::U32(ok)+env.Snapshot(ref);
}
std::string Apply(Environment& env,int kind) {
    if (!kind) return Record<RVendorCostumeItemBlueprint>(env);
    if (kind==1) return Record<RVendorWeaponItemBlueprint>(env);
    return Record<RVendorBlueprint>(env);
}
void Archive(int n) {
    catalogtest::Driver<RVendorCostumeItemBlueprint> costumes;
    catalogtest::Driver<RVendorWeaponItemBlueprint,RVendorCostumeItemBlueprint> weapons;
    catalogtest::Driver<RVendorBlueprint> vendors;
    catalogtest::Run(costumes,n,false,"vendorbp64.tmp");
    catalogtest::Run(weapons,n,false,"vendorbp64.tmp");
    catalogtest::Run(vendors,n,false,"vendorbp64.tmp");
}
void Finish() { Check(!RBlueprint::InstanceCount()); }
}
int main(int argc,char** argv) { return vendorbp::Run(argc,argv); }
