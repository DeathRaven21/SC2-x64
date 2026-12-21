#include "blueprint_types.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ProjectileBlueprint.h"

int main(int argc,char** argv) {
    using namespace Moho;
    using bptest::Check;
    Prop::RegisterReflection();
    gpg::SER_RunHelpers();
    auto* type=bptest::Describe<Prop>();
    auto* base=gpg::RTYPE_Of<Entity>();
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RPropBlueprint bp("prop",&spec);
    for (int i=argc>1?std::atoi(argv[1]):128;i>0;--i) {
        Prop prop;
        Entity& e=prop;
        bptest::CheckObject(&e,type);
        Check(gpg::REF_UpcastStatic(e.GetDerivedObjectRef(),base).mObj==&e);
        Check(e.AsProp()==&prop && !e.AsUnit() && !prop.HasUnitMotion());
        bp.mDisplay.mUniformScale=float((i*41)%127-31)*.0625f;
        prop.mConstant.mBlueprint=&bp;
        Check(prop.GetPropBlueprint()==&bp);
        std::printf("%d\n",int(prop.GetUniformScale()*16.f));
    }
}
