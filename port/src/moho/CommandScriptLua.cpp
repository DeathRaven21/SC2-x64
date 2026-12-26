#include "CommandScript.h"
#include "AniLuaInternal.h"
#include "CommandMove.h"
#include "EntityDB.h"
#include "LuaTable.h"
#include "LuaVectors.h"
#include "NavigationGoal.h"
#include "Unit.h"
#include <cstdlib>
#include "gpg/Str.h"

namespace Moho {
LuaMetatableFactory& ScriptTaskMethods() {
    static LuaMetatableFactory factory{LuaSaveSlot::ScriptTask};              // 0x6f8fb0
    return factory;
}

namespace {
using ani_lua::Invoke;
CUnitScriptTask& Self(lua_State* L) {
    return *RequireScriptObject<CUnitScriptTask>(L,1);                         // 0x6f8e80
}

int GetUnit(lua_State* L) {                                                   // 0x6f81d0
    auto* u=Self(L).mUnit;
    if (!u || !u->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}
int SetResult(lua_State* L) {                                                 // 0x6f8310
    Self(L).SetAIResult(EAiResult(LuaArgument(L,2).ToInteger()));
    return 0;
}

std::string Text(const LuaObject& o) {
    if (!o.Push()) return {};
    auto* L=o.State();
    auto* text=lua_tostring(L,-1);
    std::string out=text?text:"";
    lua_pop(L,1);
    return out;
}
SCommandTarget Target(CUnitScriptTask& task,const LuaObject& data) {          // 0x6f7f50
    auto type=Text(LuaRawField(data,"Type"));
    if (gpg::STR_ToLower(type.c_str())=="entity") {
        auto id=Text(LuaRawField(data,"EntityId"));
        auto* db=task.mSim->mEntities;
        return SCommandTarget(db?db->Find(EntId{unsigned(std::atoi(id.c_str()))}):nullptr);
    }
    return SCommandTarget(SCR_ReadVector3(LuaRawField(data,"Position")));
}
int Move(lua_State* L) {                                                      // 0x6f8470
    auto& task=Self(L);
    auto target=Target(task,LuaObject(L,2));
    if (target.mType) {
        auto cell=FootprintCell(*task.mUnit->GetFootprint(),target.Position(false));
        CreateMoveTask(task,NavigationGoal(cell),nullptr,false);
    }
    return 0;
}
int MoveNear(lua_State* L) {                                                  // 0x6f8770
    auto& task=Self(L);
    auto target=Target(task,LuaObject(L,2));
    if (target.mType) CreateMoveWithinTask(task,target.Position(false),LuaArgument(L,3).ToNumber());
    return 0;
}
constexpr LuaBinding get{"GetUnit","Get the unit performing the task",Invoke<GetUnit>};
constexpr LuaBinding set{"SetAIResult","Set the AI result, success or fail",Invoke<SetResult>};
constexpr LuaBinding moveTo{"LUnitMove","ScriptTask.LUnitMove(self,target)",Invoke<Move>};
constexpr LuaBinding moveNear{"LUnitMoveNear","ScriptTask.LUnitMoveNear(self,target,range)",Invoke<MoveNear>};
} // namespace

ScriptTaskLuaBindings::ScriptTaskLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.ScriptTask_Methods",ScriptTaskMethods(),"CUnitScriptTask"),
      mGetUnit(groups.sim,get,"CUnitScriptTask",&ScriptTaskMethods()),
      mSetAIResult(groups.sim,set,"CUnitScriptTask",&ScriptTaskMethods()),
      mMove(groups.sim,moveTo),mMoveNear(groups.sim,moveNear) {
    COMMAND_RegisterScriptTask();
}
} // namespace Moho
