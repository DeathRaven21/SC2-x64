#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "unitlayer_fixture.h"
#include "../src/moho/UnitLayer.h"

namespace unitlayer {
using namespace Moho;
struct Native final : aibrain64::Catalog {
    Sim sim;
    buildcheck::World world;
    RUnitBlueprint bp{"test",this};
    CAiBrain brain;
    aibrain64::Army army{brain,&sim};
    Unit unit;
    CUnitMotion motion{unit};
    EntityCategory categories[2];
    U bits=0;
    mutable U queries=0;
    const EntityCategory& LookupCategory(const char* name) const override {
        U bit=Category(name);
        queries=queries*5+1+bit;
        return categories[(bits>>bit)&1];
    }
    Native() {
        sim.mRules=this;
        unit.mSim=&sim;
        unit.mConstant.mBlueprint=&bp;
        bp.mBlueprintOrdinal=37;
        for (auto& c:categories) c.mHelper.mRules=this;
        categories[1].mSet.Add(37);
    }
    void Start(const Trial& b) {
        world.Begin(sim,bp,b);
        bp.mAltFootprint=world.terrain.alternate;
        bits=b.categories;queries=0;
        unit.mArmy=b.army?&army:nullptr;
        army.mVariable.mUnknown10D=b.army==2;
        unit.mVariable.mUnknown117=b.alt;
        motion.mSurfaceOffset=b.height;
        unit.mUnitMotion=b.mobileUnit?&motion:nullptr;
    }
    U Resolve(const Vector3& pos,U prior) { return ResolveUnitLayer(unit,pos,ELayer(prior)); }
};
} // namespace unitlayer
int main(int argc,char** argv) { return unitlayer::Run<unitlayer::Native>(argc,argv); }
