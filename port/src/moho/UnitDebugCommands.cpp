#include "UnitDebugCommands.h"
#include "CommandUnits.h"
#include "Damage.h"
#include "LuaUtility.h"
#include "Sim.h"
#include "SimConsole.h"
#include "Unit.h"
#include "UnitMotion.h"
#include "UnitTerrain.h"
#include <cstdlib>
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
void DamageUnit(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {    // 0x72ac10
    if (args.size()<2) {
        SIM_Message(sim,"Syntax: DamageUnit <amount>");
        return;
    }
    if (!SIM_CheckCheats(sim)) return;
    CDamage damage(sim);
    damage.mMethod=CDamage::SINGLE_TARGET;
    damage.mAmount=float(std::atof(args[1].c_str()));
    damage.mType="Debug";
    if (!context.units) return;
    for (auto* target:context.units->mMembers) {
        damage.mTarget.Set(target);
        damage.Apply(sim);
    }
}

void AddImpulse(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {    // 0x72ae00
    if (!SIM_CheckCheats(sim)) return;
    if (args.size()<4) {
        SIM_Message(sim,"Insufficient args: got %i, expected %i",int(args.size()),4);
        return;
    }
    auto number=[&](unsigned i) { return float(std::atof(args[i].c_str())); };
    const gpg::Vector3 impulse{number(1),number(2),number(3)};
    if (!context.units) return;
    for (auto* entity:context.units->mMembers) {
        auto* unit=entity ? entity->AsUnit():nullptr;
        if (!unit) continue;
        if (auto* motion=unit->mUnitMotion)
            motion->ApplyImpulse(impulse,false,std::numeric_limits<float>::max());
        // The layer change is unconditional, including units without motion.
        ChangeUnitLayer(*unit,LAYER_Air);
    }
}

void ForrestsCane(Sim& sim,const ConsoleArgs&,SimCommandArgs context) {      // 0x72af10
    auto* L=sim.mLua;
    if (!L) return;
    struct Restore {
        lua_State* L;
        int top;
        ~Restore() { lua_settop(L,top); }
    } restore{L,lua_gettop(L)};
    auto module=LuaImport(L,"/lua/sim/Buff.lua");
    if (!module.Push() || !lua_istable(L,-1)) throw LuaRuntimeError("cannot import /lua/sim/Buff.lua");
    lua_pushstring(L,"ApplyBuff");
    lua_rawget(L,-2);
    if (!context.units) return;
    for (auto* entity:context.units->mMembers) {
        lua_pushvalue(L,-1);
        if (!entity || !entity->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
        lua_pushstring(L,"FORRESTSCANE");
        if (lua_pcall(L,2,0,0)) {
            auto* message=lua_tostring(L,-1);
            throw LuaRuntimeError(message ? message:"");
        }
    }
}
} // namespace

void SIM_RegisterUnitDebugCommands() {
    static CSimConFunc damage("DamageUnit",false,DamageUnit);                 // 0x10768a0
    static CSimConFunc impulse("AddImpulse",false,AddImpulse);                // 0x1076910
    static CSimConFunc buff("ForrestsCane",false,ForrestsCane);              // 0x1076980
}
} // namespace Moho
