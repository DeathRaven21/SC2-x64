#include "SimDebugCommands.h"
#include "AiReconDB.h"
#include "CommandUnits.h"
#include "Entity.h"
#include "LuaBinder.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimConsole.h"
#include "SimEconomy.h"
#include "gpg/Log.h"
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>

namespace Moho {
namespace {
void SallyShears(Sim& sim,const ConsoleArgs&,SimCommandArgs) {               // 0x72a8f0
    if (!SIM_CheckCheats(sim)) return;
    for (std::size_t i=0;i<sim.mArmies.size();++i) {
        auto* db=sim.mArmies[i]->GetRecon();
        db->SetFogOfWar(!db->FogOfWar());
    }
}

// Both commands forward to the retail Lua profiler at 0xed8650, which
// returns immediately. They still participate in restricted command dispatch.
void KoreProfile(Sim&,const ConsoleArgs&,SimCommandArgs) {}                   // 0x72a970, 0x72a990

void BlingBling(Sim& sim,const ConsoleArgs&,SimCommandArgs context) {         // 0x72a9b0
    if (!context.army) {
        SIM_Message(sim,"No focus army.");
        return;
    }
    if (!SIM_CheckCheats(sim)) return;
    auto& economy=*context.army->GetEconomy();
    auto extra=economy.mStorage->Get();
    for (int i=0;i<3;++i) extra[i]+=10000.f;
    economy.SetStorage(extra);
    economy.Give(economy.StorageLimits(),false);
}

void AddResearchPoints(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) { // 0x72aab0
    if (!context.army) {
        SIM_Message(sim,"No focus army.");
        return;
    }
    if (args.size()<2) {
        SIM_Message(sim,"Syntax: AddResearchPoints <amount>");
        return;
    }
    if (!SIM_CheckCheats(sim)) return;
    auto& economy=*context.army->GetEconomy();
    economy.Give({0,0,float(std::atoi(args[1].c_str()))},false);
}

void ZeroExtraStorage(Sim& sim,const ConsoleArgs&,SimCommandArgs context) {  // 0x72ab90
    if (!context.army) {
        SIM_Message(sim,"No focus army.");
        return;
    }
    auto& economy=*context.army->GetEconomy();
    economy.SetStorage({0,0,economy.mStorage->Get().mResearch});
}

template<class T> const T& TestValue(Sim& sim,const char* name) {
    auto* setting=dynamic_cast<TSimConVar<T>*>(CSimConCommand::Find(name));
    if (!setting) throw std::logic_error("missing simulation test variable");
    return setting->Get(sim);
}

void TestFunc(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {       // 0x8622a0
    SIM_Message(sim,"sim=0x%08x",unsigned(reinterpret_cast<std::uintptr_t>(&sim)));
    SIM_Message(sim,"args.size()=%d",int(args.size()));
    for (std::size_t i=0;i<args.size();++i)
        SIM_Message(sim,"args[%d]=\"%s\"",int(i),args[i].c_str());
    auto* p=context.position;
    if (!p || std::isnan(p->x) || std::isnan(p->y) || std::isnan(p->z))
        SIM_Message(sim,"mousePos=INVALID");
    else SIM_Message(sim,"mousePos=[%.1f,%.1f,%.1f]",double(p->x),double(p->y),double(p->z));
    if (context.army) {
        auto& a=context.army->mConstant;
        SIM_Message(sim,"army=\"%s\" [index=%d,name=%s]",a.mPlayerName.c_str(),int(a.mIndex),a.mArmyName.c_str());
    } else SIM_Message(sim,"army=NULL");
    SIM_Message(sim,"selection.size()=%d",context.units ? int(context.units->mMembers.size()):0);
    SIM_Message(sim,"sim_TestVarBool=%s",TestValue<bool>(sim,"sim_TestVarBool") ? "true":"false");
    SIM_Message(sim,"sim_TestVar=%d",TestValue<int>(sim,"sim_TestVar"));
    SIM_Message(sim,"sim_TestVarUByte=%d",int(TestValue<unsigned char>(sim,"sim_TestVarUByte")));
    SIM_Message(sim,"sim_TestVarFloat=%f",double(TestValue<float>(sim,"sim_TestVarFloat")));
    SIM_Message(sim,"sim_TestVarStr=\"%s\"",TestValue<std::string>(sim,"sim_TestVarStr").c_str());
}

void SimLog(Sim&,const ConsoleArgs& args,SimCommandArgs) {                    // 0x862790
    auto first=args.begin();
    if (first!=args.end()) ++first;
    auto text=JoinLogArgs(first,args.end()," ");
    gpg::LOG_Printf("%s",text.c_str());
}

// SimWarn, SimError and SimAssert return immediately in the retail image.
void EmptyDiagnostic(Sim&,const ConsoleArgs&,SimCommandArgs) {}              // 0x862830..0x862850

void ScenarioMethod(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {        // 0x87ecf0
    auto* L=sim.mLua;
    if (!L || args.size()<2) return;
    auto scenario=LuaRawField(LuaObject(L,LUA_GLOBALSINDEX),"ScenarioInfo");
    auto env=LuaRawField(scenario,"Env");
    auto fn=LuaRawField(env,args[1].c_str());
    const auto top=lua_gettop(L);
    if (fn.PushArgument(L).IsPresent() && lua_toboolean(L,-1))
        LuaCallback(L,0,0,args[1].c_str());
    lua_settop(L,top);
}

void SimLua(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {        // 0x893780
    if (args.size()<2 || !SIM_CheckCheats(sim)) return;
    auto* L=sim.mLua;
    if (!L) return;
    auto* units=context.units;
    auto* selected=units && !units->mMembers.empty() ? units->mMembers[0]:nullptr;
    if (!selected || !selected->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    lua_setglobal(L,"__selected_unit");

    // Restore token separators without quoting the arguments. The selection
    // is temporary, even if the chunk reassigns the global or fails to load.
    std::string source=args[1].c_str();
    for (std::size_t i=2;i<args.size();++i) {
        source+=' ';
        source+=args[i].c_str();
    }
    SIM_Message(sim,"%s",source.c_str());
    TryLuaChunk(L,source.c_str());
    lua_pushnil(L);
    lua_setglobal(L,"__selected_unit");
}

thread_local LogCommands::Handler diagnostic;
template<bool debug>
void SimCrash(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {             // 0x862860, 0x87efc0
    if (!SIM_CheckCheats(sim)) return;
    // As for Debug_Crash, only a debug host may handle the intentional fault.
    if (diagnostic) diagnostic(LogDiagnostic::Crash,args);
    else SIM_Message(sim,"%s requires a debug handler.",debug ? "sim_DebugCrash":"SimCrash");
}
} // namespace

void SIM_SetDiagnosticHandler(LogCommands::Handler handler) {
    diagnostic=std::move(handler);
}

void SIM_RegisterDebugCommands() {
    static CSimConFunc reveal("SallyShears",false,SallyShears);              // 0x1076600
    static CSimConFunc start("KoreProfileStart",false,KoreProfile);          // 0x1076670
    static CSimConFunc stop("KoreProfileStop",false,KoreProfile);            // 0x10766e0
    static CSimConFunc bling("BlingBling",false,BlingBling);                 // 0x1076750
    static CSimConFunc points("AddResearchPoints",false,AddResearchPoints);  // 0x10767c0
    static CSimConFunc zero("ZeroExtraStorage",false,ZeroExtraStorage);      // 0x1076830
    static CSimConFunc test("sim_TestFunc",false,TestFunc);                  // 0x107f560
    static CSimConFunc log("SimLog",false,SimLog);                           // 0x107f5d0
    static CSimConFunc warn("SimWarn",false,EmptyDiagnostic);                // 0x107f640
    static CSimConFunc error("SimError",false,EmptyDiagnostic);              // 0x107f6b0
    static CSimConFunc check("SimAssert",false,EmptyDiagnostic);             // 0x107f720
    static CSimConFunc crash("SimCrash",false,SimCrash<false>);                     // 0x107f790
    static CSimConFunc method("ScenarioMethod",true,ScenarioMethod);          // 0x107fe80
    static CSimConFunc debug("sim_DebugCrash",false,SimCrash<true>);        // 0x107ff00, 0x87efc0
    static CSimConFunc chunk("SimLua",false,SimLua);                        // 0x1080110
}
} // namespace Moho
