#include "UnitQueueLua.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "CommandQueue.h"
#include "EntityClass.h"
#include "LuaTableInsert.h"
#include "LuaVectors.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int GetNumBuildOrders(lua_State* L) {                                         // 0x7c73a0
    auto* unit=Unit::Require(L,1);
    LuaObject value(L,2);
    const auto& mask=AsEntityCategory(value).mSet;
    unsigned count=0;
    if (unit->mBuilder && unit->mCommandQueue) {
        auto commands=unit->mCommandQueue->mCommands;
        for (auto& link:commands) {
            auto* cmd=link.Get();
            if (!cmd) continue;
            auto type=cmd->mVariable.mType;
            if (type!=UNITCOMMAND_BuildFactory && type!=UNITCOMMAND_BuildMobile) continue;
            auto* bp=cmd->mConstant.mBlueprint;
            if (bp && mask.Contains(unsigned(bp->mBlueprintOrdinal)))
                count+=unsigned(cmd->mVariable.mUnknown64);
        }
    }
    lua_pushnumber(L,float(int(count)));
    return 1;
}

int GetBuildOrder(lua_State* L) {                                             // 0x7c75f0
    auto* queue=Unit::Require(L,1)->mCommandQueue;
    // Extra arguments select the first order, just like an omitted index.
    int index=queue && lua_gettop(L)==2 ? LuaArgument(L,2).ToInteger() : 1;
    auto* cmd=queue ? queue->At(index>1 ? unsigned(index-1):0) : nullptr;
    if (!cmd || !cmd->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int GetCommandQueue(lua_State* L) {                                          // 0x7d14d0
    auto* unit=Unit::RequireLiveOrExpired(L,1);
    if (!unit || !unit->mCommandQueue) return 0;
    auto commands=unit->mCommandQueue->mCommands;
    lua_createtable(L,int(commands.size()),0);
    for (auto& link:commands)
        if (auto* command=link.Get()) LuaTableInsert(L,command->Table());
    return 1;
}

int GetDetailedCommandQueue(lua_State* L) {                                  // 0x7d1710
    auto* unit=Unit::Require(L,1);
    if (!unit->mCommandQueue) return 0;
    lua_newtable(L);
    auto commands=unit->mCommandQueue->mCommands;
    int index=1;
    for (auto& link:commands) {
        auto* command=link.Get();
        if (!command) continue;
        lua_newtable(L);
        auto type=command->mVariable.mType;
        auto ref=gpg::REF_Make(&type);
        lua_pushstring(L,ref.mType->GetLexical(ref).c_str());
        lua_setfield(L,-2,"type");
        if (type==UNITCOMMAND_BuildMobile && command->mConstant.mBlueprint) {
            lua_pushstring(L,command->mConstant.mBlueprint->mBlueprintId.c_str());
            lua_setfield(L,-2,"entityid");
        }
        SCR_VectorObject(L,command->mTarget.Position(false)).PushArgument(L);
        lua_setfield(L,-2,"position");
        lua_rawseti(L,-2,index++);
    }
    return 1;
}

int PrintCommandQueue(lua_State* L) {                                       // 0x7d1b40
    auto* unit=Unit::Require(L,1);
    if (!unit->mCommandQueue) return 0;
    auto commands=unit->mCommandQueue->mCommands;
    gpg::LOG_Printf("*AI DEBUG: Command List for %s: \n",unit->GetBlueprintId());
    for (auto& link:commands) {
        auto* command=link.Get();
        if (!command) continue;
        auto type=command->mVariable.mType;
        // The diagnostic switch ends at OpenVendor and omits Jump.
        std::string label=unsigned(type)>UNITCOMMAND_OpenVendor || type==UNITCOMMAND_Jump
            ? "Bad Command":UnitCommandName(type);
        if (type==UNITCOMMAND_BuildMobile) {
            label+=' ';
            if (auto* bp=command->mConstant.mBlueprint) label+=bp->mBlueprintId;
        }
        gpg::LOG_Printf("*AI DEBUG: %s\n",label.c_str());
    }
    // The original returns one result without pushing, leaving the last argument on top.
    return 1;
}

int GetCurrentMoveLocation(lua_State* L) {                                   // 0x7d21c0
    auto* unit=Unit::RequireLiveOrExpired(L,1);
    if (!unit) return 0;
    auto* command=unit->mCommandQueue ? unit->mCommandQueue->Front():nullptr;
    if (command) {
        switch (command->mVariable.mType) {
        case UNITCOMMAND_Move: case UNITCOMMAND_FormMove:
        case UNITCOMMAND_Attack: case UNITCOMMAND_FormAttack:
        case UNITCOMMAND_Patrol: case UNITCOMMAND_FormPatrol:
        case UNITCOMMAND_Reclaim: case UNITCOMMAND_Repair: case UNITCOMMAND_Capture:
        case UNITCOMMAND_TransportLoadUnits: case UNITCOMMAND_TransportReverseLoadUnits:
        case UNITCOMMAND_Upgrade: case UNITCOMMAND_Sacrifice:
        case UNITCOMMAND_AggressiveMove: case UNITCOMMAND_FormAggressiveMove: case UNITCOMMAND_Dock:
            SCR_VectorObject(L,command->mVariable.mTarget.mPosition).PushArgument(L);
            return 1;
        default: break;
        }
    }
    lua_pushboolean(L,false);
    return 1;
}

const LuaBinding methods[]={
    {"GetNumBuildOrders","Get number of factory/engineer build orders that fit in the specified category",Invoke<GetNumBuildOrders>},
    {"GetBuildOrder","GetBuildOrder(orderNum). Gets the current build order or build order # orderNum if supplied",Invoke<GetBuildOrder>},
    {"GetCommandQueue","Unit:GetCommandQueue()",Invoke<GetCommandQueue>},
    {"GetDetailedCommandQueue","Unit:GetDetailedCommandQueue()",Invoke<GetDetailedCommandQueue>},
    {"PrintCommandQueue","Unit:PrintCommandQueue()",Invoke<PrintCommandQueue>},
    {"GetCurrentMoveLocation","Unit:GetCurrentMoveLocation()",Invoke<GetCurrentMoveLocation>},
};
} // namespace

UnitQueueBindings::UnitQueueBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    UNITCOMMAND_RegisterEnums();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Unit",&UnitMethods()));
}
} // namespace Moho
