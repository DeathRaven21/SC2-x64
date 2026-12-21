#include "freshscript.h"
#include "armyinitlua_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/EntityDB.h"

namespace armyinitlua {
using namespace Moho;
static const char* args[]={"game","/NoInitialUnits"};
struct Bindings {
    CommandLine options;
    ArmySetupLuaBindings forms;
    explicit Bindings(LuaInitGroups& g) : options(skip ? 2:1,args),forms(g,&options) {}
};
static void Play(Sim& sim,const Trial& d) {
    auto* army=sim.mArmies[0];
    army->SetStartPosition({d.x,d.z});
    army->SetUnitCap(0);
    freshscript::Probe(sim.mLua,d.probe);
    for (auto* side:sim.mArmies) {
        auto& e=*side->GetEconomy();
        for (int i=0;i<3;++i) Show(Bits(e.mGiven[i]));
        for (int i=0;i<3;++i) Show(Bits(e.mRecorded[i]));
    }
    Entity* actor=nullptr;
    for (auto& entry:sim.mEntities->ArmyRange(0)) {
        Verify(!actor);
        actor=entry.second;
        Show(entry.first);
        auto& pose=actor->mVariable.mTransform28;
        U fields[7];
        std::memcpy(fields,&pose,sizeof fields);
        for (auto word:fields) Show(word);
    }
    Verify(bool(actor)!=skip);
    auto state=[&] {
        auto& allowed=army->mVariable.mCategories[1].mSet;
        Show(allowed.mFirstWord);Show(allowed.mWords.size());
        for (auto word:allowed.mWords) Show(word);
        if (actor) {
            Show(actor->mVariable.mUnknown116);
            actor->mVariable.mUnknown116=false;
        }
    };
    state();
    freshscript::Probe(sim.mLua,d.add);
    state();
    freshscript::Probe(sim.mLua,d.remove);
    state();
}
} // namespace armyinitlua

int main(int argc,char** argv) {
    return freshscript::Cases<armyinitlua::Trial,armyinitlua::Bindings>(argc,argv,armyinitlua::Play);
}
