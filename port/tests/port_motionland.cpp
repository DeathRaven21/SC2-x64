#include "motionland_fixture.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
extern "C" {
#include <lua.h>
}
#include "../src/moho/AnimTree.h"

namespace motionland {
using namespace Moho;
struct Native : CommandTaskActions {
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    ScriptState vm;
    lua_State* L=vm.Get();
    HeightMap heights{dim,dim};
    STIMap map{heights};
    PathGrid cost;
    PathGrids paths;
    Sim sim;
    RUnitBlueprint bp{"motion",&spec};
    CAnimTree anim;
    Unit unit{&sim};
    CUnitMotion motion{unit};
    Native() {
        sim.mCommandActions=this;
        sim.mMap=&map;
        sim.mPathGrids=&paths;
        paths.costs.push_back(&cost);
        unit.mConstant.mBlueprint=&bp;
        bp.mSizeX=1.25f;bp.mSizeZ=1.75f;
        unit.mUnitMotion=&motion;
        unit.mUnitVariable.mMovement=RULEUMT_Land;
        unit.mVariable.mLayer=LAYER_Land;
        CScriptObject::Register(L);
        Check(!vm.Run(setup,"@fixture"));
        lua_getglobal(L,"owner");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    bool CostumeAnimation(CAnimTree& a,const char* name,int slot,const char* detail,int value) override {
        Check(&a==&anim);
        Animation(name,slot,detail,value);
        return true;
    }
    void Begin(const Trial& t) {
        std::copy(std::begin(t.heights),std::end(t.heights),heights.Data());
        cost={dim,dim,{},t.costs};
        unit.mUnitAnimation=t.animation ? &anim:nullptr;
        unit.mNavigationAgent=t.present ? &agent:nullptr;
        unit.mVariable.mUnknown114=t.building;
        unit.mVariable.mUnknown115=t.dead;
        auto q=t.pose.rotation;
        unit.mVariable.mTransform28={{q.w,q.x,q.y,q.z},t.pose.position};
        agent.mCurrentHeading=t.current;
        agent.mPositionFlags=t.flags;
        agent.mPosition=t.agent;
        motion.mUnknown90=t.updating;
        motion.mDirection=t.direction;
        motion.mGroundNormal=t.normal;
        motion.mGroundHeight=7;
        motion.mHorizontal=HorizontalMotion(t.horizontal);
        motion.mState=MotionState(t.state);
        motion.mTurn=TurnMotion(t.turn);
        motion.mVertical=VerticalMotion(t.vertical);
    }
    void Tick(float interval) {
        auto pose=unit.GetTransform();
        motion.AdvanceLand(pose);
        Word(MotionRotationValid(pose.rotation));
        motion.SubmitPose(pose,interval);
        Raw(&unit.mPendingCoords,7);
        Word(Bits(unit.mPendingScale));
        Word(!unit.mDirty.Empty());
        unit.ApplyPending();
        Raw(&unit.mVariable.mTransform28,14);
        Word(Bits(unit.mVariable.mUnknown60));
        Word(motion.mUnknown90);
        Word(unsigned(motion.mHorizontal));
    }
    void Move(bool moving) { motion.SetMoving(moving); }
    void Turn(U v) { motion.SetTurnMotion(TurnMotion(v)); }
    void State(U v) { motion.SetMotionState(MotionState(v)); }
    void Attach() { motion.Attach(); }
    void Animate(const char* name,const char* detail) { RequestUnitAnimation(unit,name,detail); }
    void Trace() {
        Word(unsigned(motion.mState));Word(unsigned(motion.mHorizontal));
        Word(unsigned(motion.mVertical));Word(unsigned(motion.mTurn));
        Check(lua_gettop(L)==0);
        lua_getglobal(L,"result");
        std::printf("[%s]",lua_tostring(L,-1));
        lua_pop(L,1);
        Check(!vm.Run("result=''","@fixture"));
    }
};
} // namespace motionland
int main(int argc,char** argv) {
    return motionland::Run<motionland::Native>(argc>1 ? std::atoi(argv[1]):2048);
}
