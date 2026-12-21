#include "freshscript.h"
#include "unitmelee_fixture.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitMeleeLua.h"

namespace unitmelee {
using namespace Moho;
static void Play(Sim& s,const Trial& d) {
    auto& army=*s.mArmies.at(0);
    auto create=[&](int ordinal,float x,float z) {
        auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(ordinal));
        Verify(bp);
        VTransform pose{{1,0,0,0},{x,d.spawnHeight,z}};
        auto* unit=s.mSpawn->CreateUnit({army,*bp,pose,int(d.layer)});
        Verify(unit);
        return unit;
    };
    auto* actor=create(1,d.x,d.z);
    auto* target=create(!d.stationary,d.targetX,d.targetZ);
    using armycreate::Show;
    Show(target->HasUnitMotion());
    auto& fp=target->GetUnitBlueprint()->mFootprint;
    Show(U(fp.mSizeX)|(U(fp.mSizeZ)<<8));
    auto& caps=actor->GetUnitBlueprint()->mFootprint.mOccupancyCaps;
    auto saved=caps;
    if (d.order%5==0) caps=0;
    freshscript::Probe(s.mLua,d.probe);
    caps=saved;
    auto& v=actor->mVariable;
    for (auto* pose:{&v.mTransform28,&v.mTransform44,&actor->mPendingCoords}) {
        U words[7];
        std::memcpy(words,pose,sizeof words);
        for (auto word:words) Show(word);
    }
    auto* nav=actor->mNavigationAgent;
    Show(bool(nav));
    if (nav) for (float value:{nav->mPosition.x,nav->mPosition.y,nav->mPosition.z,
                               nav->mFacingX,nav->mFacingZ,nav->mHeading}) Show(mapcosts::Bits(value));
}
} // namespace unitmelee

int main(int argc,char** argv) {
    return freshscript::Cases<unitmelee::Trial,Moho::UnitMeleeBindings>(argc,argv,unitmelee::Play);
}
