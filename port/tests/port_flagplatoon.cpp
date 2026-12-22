#include "ai_brain_lua.h"
#include "flagplatoon_fixture.h"
#include "../src/moho/ArmyDebugCommands.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/Unit.h"

namespace flagplatoon {
using namespace Moho;
struct Native {
    EntityDB db;
    Sim sim;
    CAiBrain brain;
    aibrain64::Army army{brain,&sim};
    Unit units[4];
    CPlatoon p[3];
    CommandUnits selection;
    Native() {
        sim.mEntities=&db;
        for (U i=0;i<4;++i) {
            units[i].mConstant.mEntity.value=0x400000+i;
            units[i].mArmy=&army;
        }
    }
    void Add(U j,U kind,bool flag) {
        auto& g=p[j];
        g.mArmy=&army;
        g.mSim=&sim;
        g.mUniqueName="task";
        army.mPlatoons.push_back(&g);
        g.AddSquad(ESquadClass(kind),"None");
        g.mFlag130=flag;
        g.mFlag131=g.mFlag132=true;
    }
    void Assign(U owner,U kind,U j) { p[owner].Assign(units[j],ESquadClass(kind)); }
    void Select(U j) { selection.Insert(units+j); }
    void SelectRemaining(U j) { selection=CommandUnits{};Select(j); }
    void Execute() {
        auto* command=CSimConCommand::Find("FlagUnitPlatoon");
        aibrain64::Check(command && !command->mUnrestricted);
        command->Execute(sim,{}, {nullptr,nullptr,&selection});
    }
    void Trace() {
        for (auto& g:p)
            std::printf("%x ",U(g.mFlag130)|(U(g.mFlag131)<<8)|(U(g.mFlag132)<<16));
        std::puts("");
    }
};
} // namespace flagplatoon

int main(int argc,char** argv) {
    Moho::SIM_RegisterArmyDebugCommands();
    return flagplatoon::Cases<flagplatoon::Native>(argc,argv);
}
