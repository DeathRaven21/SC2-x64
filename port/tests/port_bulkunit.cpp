#include "freshscript.h"
#include "bulkunit_fixture.h"
#include "../src/moho/SimConsole.h"

namespace bulkunit {
using namespace Moho;
struct Bindings { explicit Bindings(LuaInitGroups&) {} };
static void Play(Sim& s,const Trial& t) {
    Verify(s.mArmies.size()==2);
    Unit* units[8]{};
    for (U j=0;j<t.num;++j) {
        auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(1));
        Verify(bp);
        VTransform pose{{1,0,0,0},{t.x+j*4,t.spawnHeight,t.z}};
        units[j]=s.mSpawn->CreateUnit({*s.mArmies[(j+1)%2],*bp,pose,int(t.layer)});
        Verify(units[j]);
    }
    s.mConsole.mCheatsEnabled=t.enabled;
    s.mConsole.mSender=255;
    for (int k=0;k<2;++k) {
        SIM_ExecuteCommand(s,t.command.c_str());
        for (U j=0;j<t.num;++j) {
            Show(units[j]->IsDead());
            Show(units[j]->mUnknown1A1);
        }
    }
}
} // namespace bulkunit

int main(int argc,char** argv) {
    return freshscript::Cases<bulkunit::Trial,bulkunit::Bindings>(argc,argv,bulkunit::Play);
}
