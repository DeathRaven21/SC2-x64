#include "unitimpulse_fixture.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
extern "C" {
#include <lua.h>
}

namespace impulse {
using namespace Moho;
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    RUnitBlueprint bp{"impulse",&spec};
    CRandomStream random;
    Agent agent;
    Unit unit{&sim};
    Native() {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@impulse"));
        sim.mLua=L;sim.mRandom=&random;
        lua_getglobal(L,"actor");Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        unit.mConstant.mBlueprint=&bp;
    }
    void Run(const Trial& t) {
        random.mTwister.Seed(t.seed);
        bp.mAir.mCanFly=t.canFly;
        unit.mNavigationAgent=t.agent ? &agent:nullptr;agent.mUnknown28=t.status;
        unit.mVariable.mUnknown114=t.building;unit.mVariable.mUnknown115=t.dead;
        CUnitMotion m(unit);
        unit.mVariable.mLayer=ELayer(t.mask%18);
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(t.seed%11);
        std::printf("%u ",unsigned(m.SupportsCurrentLayer()));
        unit.mVariable.mLayer=ELayer(t.layer);
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(t.movement);
        unit.mGuardState->goalMargin=t.margin;
        std::memcpy(&unit.mVariable.mTransform28,t.pose,sizeof(t.pose));
        PhysBodyParameters params;
        std::memcpy(&params,t.params,sizeof(params));
        unit.mBody=std::make_unique<SPhysBody>(nullptr,params);
        auto& b=*unit.mBody;
        b.mVelocity=t.body;
        unit.mUnitMotion=&m;
        m.mState=MotionState(t.state);
        m.mVelocity=t.velocity;m.mPreviousVelocity=t.prior;
        m.mAngularMomentum=t.spin;m.mBallisticImpulse=t.cumulative;
        m.mGravityOverride=t.overrideValue;
        m.mUnknown8D=t.mask&32;m.mUnknown8E=t.mask&64;m.mUnknown90=t.mask&128;
        m.mRollVelocity=t.prior;
        m.RecoilImpulse(t.impulse);
        Print(&m.mRollVelocity,3);
        m.ApplyImpulse(t.impulse,t.ballistic,t.gravity);
        Print(&b.mPosition,3);Print(&b.mRotation,4);Print(&b.mVelocity,3);Print(&b.mAngularMomentum,3);
        Print(&m.mVelocity,3);Print(&m.mPreviousVelocity,3);Print(&m.mAngularMomentum,3);
        Print(&m.mBallisticImpulse,3);Print(&m.mGravityOverride,1);
        std::printf("%u %u %u %u%u%u ",U(random.mTwister.mIndex),U(unit.mVariable.mLayer),U(m.mState),
                    m.mUnknown8D,m.mUnknown8E,m.mUnknown90);
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");std::printf("[%s]\n",lua_tostring(L,-1));lua_pop(L,1);
        lua_pushliteral(L,"");lua_setglobal(L,"result");
        unit.mUnitMotion=nullptr;
    }
};
} // namespace impulse
int main(int argc,char** argv) { return impulse::Cases<impulse::Native>(argc,argv); }