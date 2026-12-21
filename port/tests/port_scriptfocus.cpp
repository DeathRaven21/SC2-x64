#include "freshscript.h"
#include "scriptfocus_fixture.h"
#include "../src/moho/UnitCombatLua.h"

namespace scriptfocus {
using namespace Moho;
static void Play(Sim& s,const Trial& t) {
    Unit* units[slots]{};
    for (U j=0;j<slots;++j) {
        auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(1));
        Verify(bp);
        VTransform pose{{1,0,0,0},{t.x+j*4,t.spawnHeight,t.z}};
        auto* unit=s.mSpawn->CreateUnit({*s.mArmies[0],*bp,pose,int(t.layer)});
        Verify(unit);
        units[j]=unit;
    }
    auto& actor=*units[0];
    auto index=[&](const Entity* target) {
        for (U i=0;i<slots;++i) if (units[i]==target) return i+1;
        return U(0);
    };
    for (const auto* code:{&t.begin,&t.change,&t.finish}) {
        actor.mUnknown9B2=false;
        freshscript::Probe(s.mLua,*code);
        Show(index(actor.mRelatedUnit.Get()));
        Show(index(actor.mBuildTarget.Get()));
        Show(actor.mUnknown9B2);
        Show(U(actor.mTrackedDamage.size()));
        for (auto& hit:actor.mTrackedDamage) {
            U bits;
            std::memcpy(&bits,&hit->mAmount,sizeof bits);
            Show(index(hit->mSource.Get()));
            Show(bits);
            Show(U(hit->mTick));
        }
    }
}
} // namespace scriptfocus
int main(int argc,char** argv) {
    return freshscript::Cases<scriptfocus::Trial,Moho::UnitCombatBindings>(argc,argv,scriptfocus::Play);
}
