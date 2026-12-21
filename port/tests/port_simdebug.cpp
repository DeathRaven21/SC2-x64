#include "../src/moho/AiReconDB.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ThreadDispatch.h"
#include "simdebug_fixture.h"
extern "C" {
#include <lua.h>
}

namespace simdebug {
using namespace Moho;
struct Army final : SimArmy {
    Sim* sim=nullptr;
    CAiReconDBImpl db;
    CEconomy economy;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
    CEconomy* GetEconomy() override { return &economy; }
    void Init(Sim& s,STIMap& map,U i) {
        sim=&s;
        mRecon=&db;
        if (i<2) db.mGrids[0]=std::make_shared<CIntelGrid>(map,1);
        db.mFogOfWar=i!=0;
        SEconValue extra;
        for (U j=0;j<3;++j) {
            economy.mTotals.mTotals[j]=20+j;
            extra[j]=float(20+i+j)+.75f;
        }
        economy.mStorage=std::make_unique<CEconStorage>(economy,extra);
    }
    void Trace() {
        Show(db.mFogOfWar);
        for (auto v:{economy.mGiven,economy.mRecorded}) for (U j=0;j<3;++j) Show(Bits(v[j]));
        for (auto v:economy.mTotals.mTotals) { Show(U(v));Show(U(v>>32)); }
        for (U j=0;j<3;++j) Show(Bits(economy.mStorage->Get()[j]));
    }
};
struct Native {
    Sim sim;
    ScriptState vm;
    STIMap map{8,8};
    Army armies[3];
    Native() {
        SIM_RegisterVariables();
        sim.mLua=vm.Get();
        for (U i=0;i<3;++i) {
            armies[i].Init(sim,map,i);
            sim.mArmies.push_back(armies+i);
        }
    }
    void CheckCommand(U i) {
        auto* command=CSimConCommand::Find(names[i]);
        Check(command && !command->mUnrestricted && !command->AsVariable());
    }
    void Run(const char* command,bool cheats,U army) {
        sim.mConsole.mCheatsEnabled=cheats;
        SIM_ExecuteCommand(sim,command,{nullptr,army<3 ? armies+army:nullptr,nullptr});
    }
    void Trace() {
        for (auto& message:sim.mConsole.mMessages) std::printf("[%s]",message.c_str());
        sim.mConsole.mMessages.clear();
        for (auto& a:armies) a.Trace();
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
        Show(lua_gettop(vm.Get()));
    }
};
} // namespace simdebug

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return simdebug::Cases<simdebug::Native>(argc,argv);
}
