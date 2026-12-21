#include "ballistic_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/NavigationIndex.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitTerrain.h"
extern "C" {
#include <lua.h>
}

namespace ballistic {
using namespace Moho;
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native final : NavigationPlanner,CommandTaskActions {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    occupancy::Spatial space;
    RUnitBlueprint bp{"ballistic",&spec};
    bool prevent=false;
    Native() {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@ballistic"));
        sim.mLua=L;
        sim.mCommandActions=this;
        sim.mMap=&space.map;
        sim.mOccupancy=&space.view;
        sim.mGroupPlanner=this;
    }
    void Kill(Unit& u,Entity* by,const char* reason,float damage) override {
        Check(!by);Death(reason,damage);
        u.mVariable.mUnknown115=!prevent;
    }
    void Run(const Trial& t) {
        prevent=t.prevent;
        space.Begin(t);
        Check(space.map.SetPlayableArea({0,0,t.outside ? 4:dim,dim}));
        space.Fill(0,{0,0,dim,dim},t.blocked);
        space.Fill(1,{0,0,dim,dim},t.blocked);
        bp.mFootprint=space.main;bp.mAltFootprint=space.alternate;
        auto& physics=*sim.mPhysConstants;
        physics.mGravity=t.gravity;
        Unit u(&sim);
        lua_getglobal(L,"actor");Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        u.mConstant.mBlueprint=&bp;
        u.mVariable.mUnknown115=t.dead;u.mVariable.mUnknown117=t.alt;
        u.mVariable.mLayer=ELayer(t.layer);
        u.mUnitVariable.mMovement=decltype(u.mUnitVariable.mMovement)(t.movement);
        auto& pose=u.mVariable.mTransform28;
        std::memcpy(&pose,&t.pose,sizeof(pose));
        u.mVariable.mTransform44.position=t.previous;u.mVariable.mUnknown60=1;
        PhysBodyParameters params;
        std::memcpy(&params,t.params,sizeof(params));
        u.mBody=std::make_unique<SPhysBody>(&physics,params);
        auto& body=*u.mBody;
        body.SetTransform(pose);body.mVelocity=t.bodyVelocity;
        Agent a;
        a.mFlagsA0=1;a.mRadius=.75f;
        if (t.agent) {
            ChangeAgentLayer(a,NavigationLayer(ELayer(t.layer)));
            u.mNavigationAgent=&a;
        }
        CUnitMotion motion(u);
        u.mUnitMotion=&motion;
        motion.mState=MotionState::Ballistic;
        motion.mAngularMomentum=t.angular;
        motion.mVelocity=t.velocity;motion.mPreviousVelocity=t.previous;
        motion.mBallisticImpulse=t.impulse;motion.mGravityOverride=t.gravityOverride;
        auto next=pose;
        float dt=motion.AdvanceBallistic(next,t.layer==16);
        Dump(&dt,1);Dump(&next,7);
        Dump(&body.mPosition,3);Dump(&body.mRotation,4);Dump(&body.mVelocity,3);Dump(&body.mAngularMomentum,3);
        Dump(&motion.mVelocity,3);Dump(&motion.mPreviousVelocity,3);
        Dump(&motion.mAngularMomentum,3);Dump(&motion.mBallisticImpulse,3);
        std::printf(" %u %u %u",U(motion.mState),U(u.mVariable.mLayer),u.IsDead());
        // Continue through the regular motion dispatcher until impact,
        // including the water-to-seabed transition of a destroyed unit.
        motion.SubmitPose(next,dt);
        u.ApplyPending();
        for (unsigned j=1;j<=12 && motion.mState==MotionState::Ballistic;++j) {
            sim.mTick=int(j);
            Check(motion.Tick()==1);
            u.ApplyPending();
            std::putchar('|');
            Dump(&u.GetTransform(),7);Dump(&u.mVariable.mUnknown60,1);
            Dump(&motion.mVelocity,3);
            std::printf(" %u %u",U(motion.mState),U(u.mVariable.mLayer));
        }
        if (t.agent) {
            Dump(&a.mPosition.x,1);Dump(&a.mPosition.z,1);Dump(&a.mPosition.y,1);
            Dump(&a.mCell,1);
            for (U j=0;j<5;++j) if (a.mIndex==&Layer(j)) std::printf(" N%u",j);
        }
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");std::printf(" [%s]",lua_tostring(L,-1));lua_pop(L,1);
        lua_pushliteral(L,"");lua_setglobal(L,"result");
    }
};
} // namespace ballistic
int main(int argc,char** argv) { return ballistic::Cases<ballistic::Native>(argc,argv); }
