#include "motioninit_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
extern "C" {
#include <lua.h>
}
namespace motioninit {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 9; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory categories[2];
    bool pod=false;
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"POD"));Show(123);
        return categories[pod];
    }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    occupancy::Spatial terrain;
    Rules rules;
    RUnitBlueprint bp{"unit",&rules};
    CRandomStream random;
    Sim sim;
    Native() {
        SIM_RegisterVariables();
        CScriptObject::Register(L);Check(!vm.Run(script,"@motion"));
        sim.mMap=&terrain.map;sim.mRules=&rules;sim.mRandom=&random;
        rules.categories[1].mSet.Add(9);
    }
    void Test(const Trial& t) {
        terrain.Begin(t);
        random.mTwister.Seed(t.seed);
        rules.pod=t.pod;
        dynamic_cast<TSimConVar<float>&>(*CSimConCommand::Find("RandomElevationOffset")).Get(sim)=t.range;
        Unit u(&sim);
        lua_getglobal(L,"actor");Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        u.mConstant.mBlueprint=&bp;u.mVariable.mLayer=ELayer(t.layer);
        u.mUnknown9AF=t.air;u.mUnitVariable.mUnknown2C[0]=.25f;u.GetAttributes().mValues[1]=t.offset;
        auto* d=t.dimensions;
        bp.mSizeX=d[0];bp.mSizeY=d[1];bp.mSizeZ=d[2];
        bp.mAverageDensity=d[3];bp.mFallingDensity=d[4];
        bp.mInertiaTensorX=d[5];bp.mInertiaTensorY=d[6];bp.mInertiaTensorZ=d[7];
        bp.mCollisionOffsetX=d[8];bp.mCollisionOffsetY=d[9];bp.mCollisionOffsetZ=d[10];
        bp.mPhysics.mFuelUseTime=t.fuel;
        if (t.existing) {
            auto& old=u.RequireBody();
            old.mMass=9;old.mOffset.x=5;old.mVelocity.x=-3;
        }
        std::memcpy(&u.mVariable.mTransform28,t.pose,28);
        auto motion=CUnitMotion::Create(u);
        auto& m=*motion;
        Check(m.mUnit==&u && u.mBody && u.mBody->mConstants==sim.mPhysConstants.get());
        Raw(&u.mBody->mMass,23);
        Show(Bits(m.mFuelUseTime));Show(Bits(m.mGroundHeight));Raw(&m.mGroundNormal,3);
        Raw(&m.mDestination,3);Raw(&m.mDirection,3);Raw(&m.mVelocity,3);Raw(&m.mPreviousVelocity,3);
        Show(Bits(m.mVerticalOffset));Show(Bits(m.mSurface));
        Show(Bits(m.mSurfaceOffset));Show(Bits(m.mDiveSpeed));Show(Bits(m.mUnknown5C));
        Show(Bits(m.mJumpHeight));Show(Bits(m.mVerticalSpeed));Raw(&m.mDiveTilt,3);
        Show(m.mTargetLayer);Show(U(m.mState));Show(U(m.mHorizontal));Show(U(m.mVertical));Show(U(m.mTurn));
        Show(m.mUnknown90);Show(Bits(m.mCircleRadiusScale));Show(Bits(m.mRandomElevationOffset));
        Show(Bits(m.mTransitionTick));Raw(&m.mTransitionStart,7);Raw(&m.mTransitionEnd,7);
        Raw(&m.mBallisticImpulse,3);Show(Bits(m.mGravityOverride));
        Show(Bits(u.mUnitVariable.mUnknown2C[0]));Show(random.mTwister.mIndex);
        Check(!lua_gettop(L));lua_getglobal(L,"result");
        std::printf("%s\n",lua_tostring(L,-1));lua_settop(L,0);
        Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace motioninit
int main(int argc,char** argv) { return motioninit::Cases<motioninit::Native>(argc,argv); }
