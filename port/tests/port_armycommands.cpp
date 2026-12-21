#include "freshscript.h"
#include "armycommands_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/SimConsole.h"

namespace armycommands {
using namespace Moho;
struct Driver {
    Sim& sim;
    SimArmy* side;
    void Execute(const char* line) { SIM_ExecuteCommand(sim,line,{nullptr,side}); }
    void Probe(const char* text) { freshscript::Probe(sim.mLua,text); }
    void Trace() {
        for (auto* a:sim.mArmies) {
            const auto& v=a->mVariable;
            Show(v.mPlayerColor);Show(v.mPlayerColor2);Show(v.mArmyColor);
            for (U id:{0u,1u}) {
                auto* item=a->FindResearch(id);
                Verify(item);
                Show(item->mLevel);Show(item->mFlags);
            }
        }
        for (auto& text:sim.mConsole.mMessages) std::printf("[%s] ",text.c_str());
    }
};
static void Play(Sim& s,const Trial& t) {
    s.mConsole.mSender=0xff;
    s.mConsole.mCheatsEnabled=t.Enabled();
    Driver d{s,s.mArmies[t.Side()]};
    RunCommands(t,d);
}
} // namespace armycommands

int main(int argc,char** argv) {
    return freshscript::Cases<armycommands::Trial,Moho::ArmySetupLuaBindings>(argc,argv,armycommands::Play);
}
