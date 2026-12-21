#include "freshscript.h"
#include "stunarea_fixture.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/UnitActivityLua.h"

namespace stunarea {
using namespace Moho;
static void Play(Sim& s,const Trial& t) {
    Unit* units[slots]{};
    for (U j=0;j<slots;++j) {
        auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(1));
        Verify(bp);
        VTransform pose{{1,0,0,0},{t.x+j*4,t.spawnHeight,t.z}};
        auto* unit=s.mSpawn->CreateUnit({*s.mArmies[j%2],*bp,pose,int(t.layer)});
        Verify(unit);
        units[j]=unit;
        unit->mVariable.mUnknown116=false;
    }
    auto& random=s.mRandom->mTwister;
    random.Seed(t.seed);
    freshscript::Probe(s.mLua,t.run);
    Show(random.mIndex);
    for (auto* u:units) {
        Show(U(u->mUnitVariable.mUnknown04[2]));
        Show(u->mVariable.mUnknown116);
    }
}
} // namespace stunarea
int main(int argc,char** argv) {
    return freshscript::Cases<stunarea::Trial,Moho::StunAreaBinding>(argc,argv,stunarea::Play);
}
