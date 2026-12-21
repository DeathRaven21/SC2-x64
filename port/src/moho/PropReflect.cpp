#include "Prop.h"
#include "BlueprintType.h"
#include "ProjectileBlueprint.h"

namespace Moho {
namespace {
void DescribeProp(BlueprintType<Prop>& t) {                                   // 0x807780
    t.Base<Entity>();                                                         // 0x808100
    t.mVersion=1;
}
} // namespace

void Prop::RegisterReflection() {
    Entity::RegisterReflection();
    static BlueprintType<Prop> type("Prop",".?AVProp@Moho@@",DescribeProp);    // 0x807720
}

gpg::RType* Prop::GetClass() const { return gpg::RTYPE_Of<Prop>(); }
gpg::RRef Prop::GetDerivedObjectRef() { return {this,GetClass()}; }
RPropBlueprint* Prop::GetPropBlueprint() const { return static_cast<RPropBlueprint*>(mConstant.mBlueprint); }
float Prop::GetUniformScale() const { return GetPropBlueprint()->mDisplay.mUniformScale; }
} // namespace Moho
