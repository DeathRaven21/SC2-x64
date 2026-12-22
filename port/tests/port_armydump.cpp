#include "freshscript.h"
#include "armydump_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/ArmyStatsDump.h"
#include "../src/moho/SimConsole.h"
#include "gpg/Log.h"

namespace armydump {
using namespace Moho;
struct Bindings { explicit Bindings(LuaInitGroups&) {} };
struct Log : gpg::LogTarget {
    Log() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int level,const std::string& s,const std::vector<std::string>&,int) override {
        if (level==1) std::printf("<%s>",s.c_str());
    }
};
static void Play(Sim& sim,const Trial& t) {
    Folder folder;
    U calls=0;
    SIM_SetArmyStatsDirectoryPicker([&](){ ++calls;return folder.path; });
    for (U j=0;j<t.count;++j) {
        auto* stats=sim.mArmies[j]->GetStats();
        t.Fill(j,[&](const char* name,float v){ stats->Set(name,v); },
            [&](const char* name,U i,float v){
                auto* bp=dynamic_cast<RUnitBlueprint*>(sim.mRules->AtOrdinal(i));
                Verify(bp);
                stats->AddBlueprintStat(name,bp,v);
            });
    }
    sim.mConsole.mSender=0xff;
    Log log;
    Commands(t,folder,[&](const char* line,bool cheats){
        sim.mConsole.mCheatsEnabled=cheats;
        SIM_ExecuteCommand(sim,line,{nullptr,sim.mArmies.front()});
    });
    Verify(calls==1);
    for (auto& line:sim.mConsole.mMessages) std::printf("[%s]",line.c_str());
    SIM_SetArmyStatsDirectoryPicker({});
}
} // namespace armydump
int main(int argc,char** argv) {
    return freshscript::Cases<armydump::Trial,armydump::Bindings>(argc,argv,armydump::Play);
}
