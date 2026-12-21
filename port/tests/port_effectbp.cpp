#include "effectbp_fixture.h"
#include "../src/moho/EffectBlueprint.h"

namespace effectbp {
using namespace Moho;
using namespace bptest;
static gpg::RType* types[3];
void Setup(bool binary) {
    EFX_RegisterBlueprintReflection();
    EFX_RegisterBlueprintReflection();
    types[0]=gpg::RTYPE_Of<REmitterBlueprint>();
    types[1]=gpg::RTYPE_Of<RTrailBlueprint>();
    types[2]=gpg::RTYPE_Of<RBeamBlueprint>();
    if (binary) return;
    Describe<REffectBlueprint>();
    Describe<REmitterBlueprint>();
    Describe<RTrailBlueprint>();
    Describe<RBeamBlueprint>();
    Constructors<REmitterBlueprint>();
    Constructors<RTrailBlueprint>();
    Constructors<RBeamBlueprint>();
}
std::string Apply(Environment& env,int which,bool reset) {
    auto* type=types[which];
    auto ref=type->NewRef();
    auto* obj=static_cast<REffectBlueprint*>(ref.mObj);
    CheckObject(obj,type);
    Check(obj->AsEmitter()==(which==0 ? obj : nullptr));
    Check(obj->AsTrail()==(which==1 ? obj : nullptr));
    Check(obj->AsBeam()==(which==2 ? obj : nullptr));
    bool ok=env.Apply(ref);
    auto result=bpdata::U32(ok)+env.Snapshot(ref);
    if (reset) {
        obj->Reset();
        result+=env.Snapshot(ref);
    }
    ref.Delete();
    return result;
}
void Finish() {}
}
int main(int argc,char** argv) { return effectbp::Run(argc,argv); }
