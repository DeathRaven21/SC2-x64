#include "entityaccess_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CollisionBeam.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"

namespace entityaccess {
using namespace Moho;
struct Native : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    struct Agent final : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override {}
    } agent;
    STIMap map{16,16};
    SpatialDB db{16,16};
    gpg::BitArray2D mask{16,16};
    BuildOccupancy space{map,mask,mask,&db};
    Sim sim;
    RUnitBlueprint unitBp{"unit",this};
    RPropBlueprint propBp{"prop",this};
    Entity object;
    Unit unit{&sim};
    Prop prop;
    std::unique_ptr<CollisionBeam> beam;
    Native() {
        sim.mOccupancy=&space;
        beam=std::make_unique<CollisionBeam>(sim);
        unit.mConstant.mBlueprint=&unitBp;
        prop.mConstant.mBlueprint=&propBp;
    }
    static void Time(__time64_t value) { Calendar(_gmtime64(&value)); }
    void Case(U i,int type) {
        Entity* list[]={&object,&unit,&prop,beam.get()};
        auto& entity=*list[type];
        auto* saved=entity.mConstant.mBlueprint;
        unitBp.mBlueprintId=Name(i)?Name(i):"";
        entity.mConstant.mBlueprint=Name(i)?&unitBp:nullptr;
        Description(entity.Describe().c_str(),&entity,i);
        std::printf(" %u",unsigned(entity.BoneCount()));
        entity.mConstant.mBlueprint=saved;
        entity.mVariable.mUnknown110=Texture(i);
        unit.mNavigationAgent=i&1 ? &agent : nullptr;
        unitBp.mDisplay.mUniformScale=Scale(i);
        propBp.mDisplay.mUniformScale=Scale(i+51);
        sim.mTick=i;
        auto* asUnit=entity.AsIUnit();
        auto* asBeam=entity.AsCollisionBeam();
        auto* nav=entity.GetNavigationAgent();
        Require(!asUnit || asUnit==&unit);
        Require(!asBeam || asBeam==beam.get());
        Require(!nav || nav==&agent);
        auto progress=entity.Materialize(type==1 || type==2 ? 0.f : Amount(i));
        Display(type,asUnit,asBeam,nav,entity.GetUniformScale(),entity.GetTextureSetIndex(),progress);
    }
};
} // namespace entityaccess

int main(int argc,char** argv) {
    return entityaccess::Run<entityaccess::Native>(argc>1?std::atoi(argv[1]):512);
}
