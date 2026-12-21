#include "AiNavigatorLua.h"
#include "AiNavigator.h"
#include "AiNavigatorReflect.h"
#include "LuaVectors.h"
#include "NavigationGoal.h"
#include "ScriptObjectCast.h"
#include "Unit.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Navigator=CAiNavigatorImpl;

template<int (*fn)(lua_State*,Navigator&)> int Invoke(lua_State* L) {
    try { return fn(L,*RequireScriptObject<Navigator>(L,1)); }                 // 0x664fd0
    catch (const std::exception& e) { lua_pushstring(L,e.what()); }
    return lua_error(L);
}

int SetGoal(lua_State* L,Navigator& nav) {                                    // 0x662bc0
    auto position=SCR_ReadVector3(LuaObject(L,2));
    auto* unit=nav.GetUnit();
    auto* fp=unit ? unit->GetFootprint():nullptr;
    if (!fp) throw LuaRuntimeError("navigator has no unit footprint");
    nav.SetGoal(NavigationGoal(FootprintCell(*fp,position)),false);
    return 0;
}
int SetDestUnit(lua_State* L,Navigator& nav) {                                 // 0x662e50
    nav.Track(Entity::Require(L,2));
    return 0;
}
int AbortMove(lua_State*,Navigator& nav) { nav.AbortMove(true);return 0; }     // 0x663000
int Resume(lua_State*,Navigator& nav) { nav.NotifyReset();return 0; }          // 0x663130
int Speed(lua_State* L,Navigator& nav) {                                       // 0x663260
    nav.SetSpeedThroughGoal(LuaArgument(L,2).ToBoolean());
    return 0;
}
// The two script names call the same +0x30 virtual.
int Position(lua_State* L,Navigator& nav) {                                    // 0x6633b0 / 0x663550
    SCR_VectorObject(L,nav.CurrentGoal()).PushArgument(L);
    return 1;
}
int Status(lua_State* L,Navigator& nav) {                                      // 0x6636f0
    lua_pushnumber(L,float(nav.GetStatus()));
    return 1;
}
int GoodPath(lua_State* L,Navigator& nav) {                                    // 0x663840
    lua_pushboolean(L,nav.IsSteering());
    return 1;
}
int Ignore(lua_State* L,Navigator& nav) {                                      // 0x663990
    nav.SetMoving(LuaArgument(L,2).ToBoolean());
    return 0;
}
int Ignoring(lua_State* L,Navigator& nav) {                                    // 0x663ae0
    lua_pushboolean(L,nav.IsMoving());
    return 1;
}
int AtGoal(lua_State* L,Navigator& nav) {                                      // 0x663c30
    lua_pushboolean(L,nav.ReachedGoal());
    return 1;
}
} // namespace

const std::array<LuaBinding,12> AiNavigatorLuaBindings::entries{{
    {"SetGoal","Set the navigator's destination as a particular position",Invoke<SetGoal>},
    {"SetDestUnit","Set the navigator's destination as another unit (chase/follow)",Invoke<SetDestUnit>},
    {"AbortMove","Abort the current move and put the navigator back to an idle state",Invoke<AbortMove>},
    {"BroadcastResumeTaskEvent","Broadcast event to resume any listening task that is currently suspended",Invoke<Resume>},
    {"SetSpeedThroughGoal"," Set flag in navigator so the unit will know whether to stop at final goal  or speed through it. This would be set to True during a patrol or a series  of waypoints in a complex path.",Invoke<Speed>},
    {"GetCurrentTargetPos","This returns the current navigator target position for the unit",Invoke<Position>},
    {"GetGoalPos","This returns the current goal position of our navigator",Invoke<Position>},
    {"GetStatus","",Invoke<Status>},
    {"HasGoodPath","",Invoke<GoodPath>},
    {"IgnoreFormation","",Invoke<Ignore>},
    {"IsIgnorningFormation","",Invoke<Ignoring>},
    {"AtGoal","",Invoke<AtGoal>}
}};

AiNavigatorLuaBindings::AiNavigatorLuaBindings(LuaInitGroups& groups) {
    NAVIGATOR_RegisterReflection();
    auto& factory=AiNavigatorMethods();
    constexpr auto type="CAiNavigatorImpl";
    mForms.push_back(std::make_unique<CScrLuaClassBinder>(groups.sim,"moho.navigator_methods",factory,type));
    for (auto& entry:entries)
        mForms.push_back(std::make_unique<CScrLuaBinder>(groups.sim,entry,type,&factory));
}
} // namespace Moho
