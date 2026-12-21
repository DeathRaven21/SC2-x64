#include "SimDebugCommands.h"
#include "AiReconDB.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimConsole.h"
#include "SimEconomy.h"
#include <cstdlib>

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
} // namespace

void SIM_RegisterDebugCommands() {
    static CSimConFunc reveal("SallyShears",false,SallyShears);              // 0x1076600
    static CSimConFunc start("KoreProfileStart",false,KoreProfile);          // 0x1076670
    static CSimConFunc stop("KoreProfileStop",false,KoreProfile);            // 0x10766e0
    static CSimConFunc bling("BlingBling",false,BlingBling);                 // 0x1076750
    static CSimConFunc points("AddResearchPoints",false,AddResearchPoints);  // 0x10767c0
    static CSimConFunc zero("ZeroExtraStorage",false,ZeroExtraStorage);      // 0x1076830
}
} // namespace Moho
