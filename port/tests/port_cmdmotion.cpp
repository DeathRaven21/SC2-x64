#include "../src/moho/AiTransport.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandTask.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "cmdmotion_fixture.h"
extern "C" {
#include <lua.h>
}

namespace motiontest {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Transport : IAiTransport {
    bool reply;
    explicit Transport(bool result) : reply(result) {}
    bool IsTeleporter() const override { return true; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool) override { return {}; }
    bool CanLoad(const RUnitBlueprint*) const override { return false; }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3 p) override {
        TracePoint({p.x,p.y,p.z});
        return reply;
    }
};
struct Parent : CCommandTask {
    int Execute() override { std::abort(); }
};
static int Event(lua_State* L) {
    Check(lua_gettop(L)==3 && lua_istable(L,1));
    TraceEvent(lua_tostring(L,2),lua_tostring(L,3));
    return 0;
}
struct Native {
    ScriptState vm;
    Sim sim;
    Spec spec;
    RUnitBlueprint bp{"motion",&spec};
    Unit unit{&sim};
    CUnitMotion motion{unit};
    Agent agent;
    Parent task;
    Transport transport;
    STIMap map{8,8};
    gpg::BitArray2D bits{width,height};
    BuildOccupancy grid{map,bits,bits,nullptr,&bits};
    explicit Native(const Data& d) : transport(d.reply) {
        auto* L=vm.Get();
        CScriptObject::Register(L);
        lua_newtable(L);
        lua_pushcfunction(L,Event);
        lua_setfield(L,-2,"OnMotionVertEventChange");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        sim.mOccupancy=&grid;
        sim.mTick=int(d.now);
        unit.mConstant.mBlueprint=&bp;
        unit.mUnitMotion=&motion;
        unit.mNavigationAgent=d.withAgent?&agent:nullptr;
        unit.mTransport=&transport;
        unit.mVariable.mLayer=ELayer(d.layer);
        unit.mUnitVariable.mUnknown20=d.bits;
        unit.mUnitVariable.mUnknown04[4]=int(d.previous);
        bp.mGeneral.mTeleportCooldown=d.cooldown;
        motion.mVertical=VerticalMotion(d.motion);
        agent.mFacingX=-1.5f;agent.mFacingZ=4.5f;
        task.mUnit=&unit;
    }
    void Heading(Point p) {
        motion.SetHeading({p.x,p.y,p.z});
        Show(Bits(agent.mHeading));Show(Bits(agent.mFacingX));Show(Bits(agent.mFacingZ));
    }
    void Layer(int to) {
        NavigationGoal goal(SOCellPos{});
        goal.layer=ELayer(to);
        Check(!ChangeLayerCommand(task,goal));
        Show(U(unit.mUnitVariable.mUnknown20));Show(motion.mTargetLayer);
        Show(U(motion.mVertical));Show(motion.mUnknown90);
    }
    void Teleport(const Data& d) {
        SCommandTarget target;
        target.mType=STITARGET_Position;
        target.mPosition={d.point.x,d.point.y,d.point.z};
        Check(!TeleportCommand(task,target));
        Show(U(unit.mUnitVariable.mUnknown04[4]));
    }
    void Grid() {
        auto r=unit.mReservedArea;
        Show(r.x0);Show(r.y0);Show(r.x1);Show(r.y1);Show(unit.mUnknown9B3);
        for (U i=0;i<2*height;++i) Show(bits.mBits[i]);
    }
    void Reserve(Rect r,bool flag) { ReserveCommandArea(unit,{r.x0,r.y0,r.x1,r.y1},flag);Grid(); }
    void Release() { ReleaseCommandArea(unit);Grid(); }
};
} // namespace motiontest
int main(int argc,char** argv) {
    return motiontest::Cases<motiontest::Native>(argc,argv);
}
