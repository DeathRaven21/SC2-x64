#include "physbody_fixture.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"

namespace physbody {
using namespace Moho;
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    void operator()(const Trial& t) {
        Sim sim;
        RUnitBlueprint bp{"body",&spec};
        Unit unit(&sim);
        auto* p=t.params;
        bp.mSizeX=p[0];bp.mSizeY=p[4];bp.mSizeZ=p[5];
        bp.mAverageDensity=p[6];bp.mFallingDensity=p[1];
        bp.mInertiaTensorX=p[2];bp.mInertiaTensorY=p[3];bp.mInertiaTensorZ=p[7];
        bp.mCollisionOffsetX=t.angular[0];bp.mCollisionOffsetY=t.angular[1];bp.mCollisionOffsetZ=t.angular[2];
        if (t.body) unit.mConstant.mBlueprint=&bp;
        std::memcpy(&unit.mVariable.mTransform28,t.pose,28);
        auto& body=unit.RequireBody();
        if (&body!=unit.mBody.get() || body.mConstants!=sim.mPhysConstants.get()) std::abort();
        static_assert(sizeof(body)==sizeof(void*)+23*sizeof(float)+4);
        Dump(&body.mMass,23);
        unit.mVariable.mTransform28.position.x=55;bp.mSizeX=2;
        if (&body!=&unit.RequireBody()) std::abort();
        Dump(&body.mMass,23);
    }
};
} // namespace physbody
int main(int argc,char** argv) { return physbody::Run<physbody::Native>(argc,argv); }
