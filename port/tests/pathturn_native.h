#pragma once
#include "pathturn_fixture.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/AiPathLimits.h"

namespace pathturn {
using namespace Moho;

struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Body {
    Spec spec;
    RUnitBlueprint bp{"spline",&spec};
    void Configure(Unit& unit,const Input& d) {
        unit.mConstant.mBlueprint=&bp;
        auto& p=bp.mPhysics;
        p.mMaxSpeed=d.maxSpeed;p.mMaxSpeedReverse=d.maxReverse;
        p.mMaxAcceleration=d.acceleration;p.mMaxBrake=d.brake;
        p.mMaxSteerForce=d.steer;p.mRotateOnSpotThreshold=d.threshold;
        p.mTurnFacingRate=d.facingRate;p.mTurnRadius=d.radius;
        p.mTurnRate=d.turnRate;p.mRotateOnSpot=d.rotate;
        auto& factors=unit.GetAttributes().mValues;
        factors[2]=d.speedScale;factors[3]=d.accScale;factors[4]=d.turnScale;
        unit.mGuardState->goalMargin=d.cap;
        const auto* q=d.rotation;
        unit.mVariable.mTransform28={{q[0],q[1],q[2],q[3]},d.from};
    }
};
} // namespace pathturn