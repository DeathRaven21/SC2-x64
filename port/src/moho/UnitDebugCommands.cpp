#include "UnitDebugCommands.h"
#include "ArmyStats.h"
#include "CommandUnits.h"
#include "CommandTaskActions.h"
#include "EntityDB.h"
#include "EntityRuntime.h"
#include "SimArmy.h"
#include "Damage.h"
#include "LuaUtility.h"
#include "Sim.h"
#include "SimConsole.h"
#include "Unit.h"
#include "UIConsole.h"
#include "UnitBlueprint.h"
#include "UnitCount.h"
#include "UnitEconomy.h"
#include "UnitLifecycle.h"
#include "UnitMotion.h"
#include "UnitTerrain.h"
#include "gpg/Log.h"
#include <algorithm>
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

template<class F>
void VisitUnits(Sim& sim,const ConsoleArgs& args,F visit) {
    auto scan=[&](EntityDB::Range range) {
        for (auto& entry:range) {
            if (!entry.second) break;
            if (auto* unit=entry.second->AsUnit()) visit(*unit);
        }
    };
    if (args.size()<=1) {
        if (sim.mEntities) scan(sim.mEntities->Units());
        return;
    }
    for (std::size_t i=1;i<args.size();++i) {
        auto index=unsigned(std::atoi(args[i].c_str()));
        if (index>=sim.mArmies.size()) continue;
        if (auto* army=sim.mArmies[index]) {
            auto* owner=army->GetSim();
            if (owner && owner->mEntities)
                scan(owner->mEntities->ArmyRange(army->mConstant.mIndex));
        }
    }
}

void KillAll(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {               // 0x7b1530
    if (!SIM_CheckCheats(sim)) return;
    // Kill can run unit scripts. Finish scanning before the first callback.
    CommandUnits selected;
    VisitUnits(sim,args,[&](Unit& unit) { selected.Insert(&unit); });
    for (auto* entity:selected.mMembers)
        RequireCommandActions(&sim).Kill(*entity->AsUnit(),nullptr,"",0.f);
}

void DestroyAll(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {            // 0x7b1740
    if (!SIM_CheckCheats(sim)) return;
    VisitUnits(sim,args,[](Unit& unit) { MarkDestroyed(unit); });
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
// 0x7d6990, 0x7d69c0, 0x7d69f0 and 0x7d6a40
template<void (*set)(Unit&,bool),bool active>
void ChangeEconomy(Sim&,const ConsoleArgs&,SimCommandArgs context) {
    if (!context.units) return;
    for (auto* entity:context.units->mMembers)
        if (auto* unit=entity ? entity->AsUnit():nullptr) set(*unit,active);
}

void ClearAIStateStats(Unit& unit) {                                          // 0x79ff90
    std::string path="AIDebug_"+unit.StatsName();
    if (unit.mArmy) {
        if (auto* stats=unit.mArmy->GetStats()) stats->Remove(path.c_str());
    }
}

template<bool enabled>
void DebugAIStates(Sim&,const ConsoleArgs&,SimCommandArgs context) {          // 0x7d6a90, 0x7d6ac0
    if (!context.units) return;
    for (auto* entity:context.units->mMembers) {
        auto* unit=entity ? entity->AsUnit():nullptr;
        if (!unit) continue;
        unit->EnsureLifecycle().mUnknown9AA=enabled;
        if (!enabled) ClearAIStateStats(*unit);
    }
}

void TrackStats(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {      // 0x899b80
    if (args.size()<2) {
        SIM_Message(sim,"usage: %s <true|false|reset>",args[0].c_str());
        return;
    }
    if (args[1]=="reset") {
        for (auto* army:sim.mArmies) {
            if (army)
                if (auto* stats=army->GetStats()) stats->Remove("RealTimeStats");
        }
        return;
    }
    if (!context.units) return;
    for (auto* entity:context.units->mMembers)
        if (entity && entity->mArmy==context.army) entity->mTrackWeaponStats=args[1]=="true";
}

void DumpUnits(Sim& sim,const ConsoleArgs&,SimCommandArgs) {                  // 0x899cd0
    if (!SIM_CheckCheats(sim) || !sim.mEntities) return;
    std::vector<UnitCount> rows;
    for (auto& entry:sim.mEntities->Units()) {
        auto* unit=entry.second ? entry.second->AsUnit():nullptr;
        auto* bp=unit ? unit->GetUnitBlueprint():nullptr;
        if (!bp) continue;
        auto it=std::find_if(rows.begin(),rows.end(),[bp](const UnitCount& row) {
            return row.blueprint==bp;
        });
        if (it==rows.end()) InsertUnitCount(rows,rows.size(),{bp,1});
        else ++it->count;
    }
    SortUnitCounts(rows,int(rows.size()));
    for (const auto& row:rows) gpg::LOG_Printf("%s %i",row.blueprint->mBlueprintId.c_str(),row.count);
}
} // namespace

void SIM_RegisterUnitDebugCommands() {
    static CSimConFunc damage("DamageUnit",false,DamageUnit);                 // 0x10768a0
    static CSimConFunc impulse("AddImpulse",false,AddImpulse);                // 0x1076910
    static CSimConFunc buff("ForrestsCane",false,ForrestsCane);              // 0x1076980
    static CSimConFunc kill("KillAll",false,KillAll);                         // 0x107a150
    static CSimConFunc destroy("DestroyAll",false,DestroyAll);                // 0x107a1c0
    static CSimConFunc consumeOn("DebugSetConsumptionActive",false,
        ChangeEconomy<SetUnitConsumption,true>);                                     // 0x107bd90
    static CSimConFunc consumeOff("DebugSetConsumptionInActive",false,
        ChangeEconomy<SetUnitConsumption,false>);                                     // 0x107be00
    static CSimConFunc produceOn("DebugSetProductionActive",false,
        ChangeEconomy<SetUnitProduction,true>);                                     // 0x107be70
    static CSimConFunc produceOff("DebugSetProductionInActive",false,
        ChangeEconomy<SetUnitProduction,false>);                                     // 0x107bee0
    static CSimConFunc statesOn("DebugAIStatesOn",false,DebugAIStates<true>);   // 0x107bf50
    static CSimConFunc statesOff("DebugAIStatesOff",false,DebugAIStates<false>); // 0x107bfc0
    static CSimConFunc track("TrackStats",false,TrackStats);                   // 0x1080610
    static CSimConFunc dump("DumpUnits",false,DumpUnits);                      // 0x1080680
    static CSimConFunc scale("SetUnitScaleMod",false,
        [](Sim& sim,const ConsoleArgs& args,SimCommandArgs) {                  // 0xa35180
            UIConsole::Get().AdjustUnitScale(sim,args.size()>1 ? float(std::atof(args[1].c_str())):1.f);
        });
    static CSimConFunc increase("IncUnitScale",false,
        [](Sim& sim,const ConsoleArgs&,SimCommandArgs) {                       // 0xa35210
            auto& ui=UIConsole::Get();
            ui.AdjustUnitScale(sim,ui.scaleStep);
        });
    static CSimConFunc decrease("DecUnitScale",false,
        [](Sim& sim,const ConsoleArgs&,SimCommandArgs) {                       // 0xa35230
            auto& ui=UIConsole::Get();
            ui.AdjustUnitScale(sim,-ui.scaleStep);
        });
}
} // namespace Moho
