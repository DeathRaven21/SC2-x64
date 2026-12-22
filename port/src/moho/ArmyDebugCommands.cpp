#include "ArmyDebugCommands.h"
#include "ArmyStatsDump.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "EntityScript.h"
#include "LuaDiagnostic.h"
#include "Platoon.h"
#include "PlatoonTask.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimConsole.h"
#include "SimDataBindings.h"
#include "Unit.h"
#include "gpg/Str.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
char hostKey;
AiBrainLuaHost& Host(lua_State* L) {
    if (L) {
        lua_pushlightuserdata(L,&hostKey);
        lua_rawget(L,LUA_REGISTRYINDEX);
        auto* host=static_cast<AiBrainLuaHost*>(lua_touserdata(L,-1));
        lua_pop(L,1);
        if (host) return *host;
    }
    static SimScriptHost defaults;
    return defaults;
}

AiSkirmishStrategicManager* Strategy(SimArmy* army) {
    auto* brain=army ? army->GetBrain():nullptr;
    return brain ? brain->GetStrategicManager():nullptr;
}

ESkirmishPlatoonTaskType TaskType(lua_State* L,const char* name) {
    SKIRMISH_RegisterEnums();
    auto type=NoPlatoonTask;
    struct Request { const char* name; gpg::RRef ref; };
    Request request{name,gpg::REF_MakeDynamic(&type)};                        // 0x72b990
    // This conversion can raise a Lua error. A console command may be
    // invoked without a Lua caller to catch it.
    if (!L) {
        if (!request.ref.mType->SetLexical(request.ref,name))
            throw LuaRuntimeError(std::string("Invalid enum value ")+name);
    } else if (lua_cpcall(L,[](lua_State* state) {
        auto& r=*static_cast<Request*>(lua_touserdata(state,1));
        LuaSetEnum(state,r.ref,r.name);
        return 0;
    },&request)) {
        const char* text=lua_tostring(L,-1);
        std::string message=text ? text:"";
        lua_pop(L,1);
        throw LuaRuntimeError(message);
    }
    return type;
}

void SetArmyColor(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {          // 0x820630
    if (args.size()<4) {
        SIM_Message(sim,"syntax: SetArmyColor(army, primary color, secondary color)");
        return;
    }
    int index=std::atoi(args[1].c_str());
    if (unsigned(index)>=sim.mArmies.size() || !sim.mArmies[index]) {
        SIM_Message(sim,"Invalid army %i",index);
        return;
    }
    auto& v=sim.mArmies[index]->mVariable;
    v.mArmyColor=v.mPlayerColor=unsigned(gpg::STR_Xtoi(args[2].c_str()));
    v.mPlayerColor2=unsigned(gpg::STR_Xtoi(args[3].c_str()));
}

void CompleteAllResearch(Sim& sim,const ConsoleArgs&,SimCommandArgs context) { // 0x8214d0
    if (SIM_CheckCheats(sim) && context.army) context.army->UnlockAllResearch();
}

void FlagUnitPlatoon(Sim&,const ConsoleArgs&,SimCommandArgs context) {        // 0x855c00
    if (!context.units) return;
    for (auto* member:context.units->mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || !unit->mArmy) continue;
        ESquadClass squad{};
        if (auto* platoon=unit->mArmy->FindPlatoon(*unit,squad)) platoon->mFlag130=true;
    }
}

void CreatePlatoon(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) { // 0x72b0b0
    if (args.size()<2) {
        SIM_Message(sim,"Syntax: CreatePlatoon <taskName>");
        return;
    }
    if (!context.army) return;
    auto* platoon=context.army->MakePlatoon("","");
    if (context.units)
        for (auto* entity:context.units->mMembers)
            if (auto* unit=entity ? entity->AsUnit():nullptr)
                platoon->Assign(*unit,SQUADCLASS_Attack);
    if (!platoon->Units().mMembers.empty())
        platoon->mController->Select(TaskType(sim.mLua,args[1].c_str()));
}

void CreateSkirmishBase(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) { // 0x72b1f0
    if (args.size()<4) {
        SIM_Message(sim,"Syntax: CreateSkirmishBase <baseName> <x> <z>");
        return;
    }
    auto number=[&](unsigned i) { return float(std::atof(args[i].c_str())); };
    if (auto* manager=Strategy(context.army))
        manager->AddBase(args[1].c_str(),{number(2),100.f,number(3)},100.f);
}

void AddEngineer(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {   // 0x72b2d0
    if (args.size()<2) {
        SIM_Message(sim,"Syntax: AddEngineer <baseName>");
        return;
    }
    auto* manager=Strategy(context.army);
    auto* base=manager ? manager->FindBase(args[1].c_str()):nullptr;
    if (!base || !context.units) return;
    for (auto* entity:context.units->mMembers)
        if (auto* unit=entity ? entity->AsUnit():nullptr)
            base->AiSkirmishBase::UnitCompleted(*unit);
}

void PrintResourceData(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) { // 0x72b380
    if (args.empty()) {
        SIM_Message(sim,"Syntax: AI_PrintResourceManagerData");
        return;
    }
    if (auto* manager=Strategy(context.army); manager && manager->mResources)
        manager->PrintResourceData();
}

void SetVeterancyLevel(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) { // 0x72b3e0
    if (!SIM_CheckCheats(sim)) return;
    if (args.size()<2) {
        SIM_Message(sim,"Syntax: SetVeterancyLevel <number>");
        return;
    }
    if (!context.units) return;
    for (auto* entity:context.units->mMembers)
        if (entity) CallEntityIntegerMethod(*entity,"SetVeterancy",std::atoi(args[1].c_str()));
}

void DumpStats(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {          // 0x898270
    if (args.size()<2) {
        SIM_Message(sim,"usage: DebugDumpArmyStats armyIndex");
        return;
    }
    auto index=unsigned(std::atoi(args[1].c_str()));
    if (index<sim.mArmies.size())
        if (auto* army=sim.mArmies[index])
            if (auto* stats=army->GetStats()) DumpArmyStats(*stats);
}

void DumpNetData(Sim& sim,const ConsoleArgs&,SimCommandArgs) {               // 0x72b4a0
    const auto armies=sim.mArmies;
    for (auto* army:armies)
        if (auto* brain=army ? army->GetBrain():nullptr)
            brain->DumpNetData(Host(sim.mLua));
}
} // namespace

void SIM_SetDebugLuaHost(lua_State* L,AiBrainLuaHost* host) {
    lua_pushlightuserdata(L,&hostKey);
    if (host) lua_pushlightuserdata(L,host);
    else lua_pushnil(L);
    lua_rawset(L,LUA_REGISTRYINDEX);
}

void SIM_RegisterArmyDebugCommands() {
    static CSimConFunc platoon("CreatePlatoon",false,CreatePlatoon);          // 0x10769f0
    static CSimConFunc base("CreateSkirmishBase",false,CreateSkirmishBase);  // 0x1076a60
    static CSimConFunc engineer("AddEngineer",false,AddEngineer);             // 0x1076ad0
    static CSimConFunc resources("AI_PrintResourceManagerData",false,PrintResourceData); // 0x1076b40
    static CSimConFunc veteran("SetVeterancyLevel",false,SetVeterancyLevel);  // 0x1076bb0
    static CSimConFunc network("DumpNetData",false,DumpNetData);             // 0x1076c20
    static CSimConFunc colors("SetArmyColor",false,SetArmyColor);            // 0x107dd20
    static CSimConFunc research("CompleteAllResearch",false,CompleteAllResearch); // 0x107de50
    static CSimConFunc flag("FlagUnitPlatoon",false,FlagUnitPlatoon);         // 0x107f170
    static CSimConFunc dump("DebugDumpArmyStats",false,DumpStats);           // 0x1080440
}
} // namespace Moho
