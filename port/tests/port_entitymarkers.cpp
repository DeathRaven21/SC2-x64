#include "freshmodel.h"
#include "entitymarkers_fixture.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityMarkerLua.h"
#include "../src/moho/EntityLua.h"

namespace entitymarkers {
using namespace Moho;
struct Bindings {
    EntityLuaBindings entities;
    EntityMarkerBindings methods;
    explicit Bindings(LuaInitGroups& g) : entities(g),methods(g) {}
};
static void Sounds(const STISharedStrings& m) {
    Show(m ? m->size():0);
    if (m) for (auto& [key,value]:*m) { Name(key.c_str());Name(value.c_str()); }
}
static void Play(Sim& s,const Trial& d) {
    auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(0));
    Verify(bp);
    VTransform origin{{1,0,0,0},{d.x,0,d.z}};
    auto* actor=s.mSpawn->CreateUnit({*s.mArmies.at(0),*bp,origin,1});
    Verify(actor);
    freshscript::Model mesh(actor,"/test/mesh.scm");
    freshscript::Probe(s.mLua,d.probe);
    for (auto& [id,e]:s.mEntities->ByType(5)) {
        Show(id);Show(e->ArmyIndex());Sounds(e->mVariable.mStrings);
    }
    Show(s.mSounds.size());
    for (auto& x:s.mSounds) {
        Name(x.mName.c_str());Show(x.mKind);
        if (x.mKind==1) {
            Show(Bits(x.mPosition.x));Show(Bits(x.mPosition.y));Show(Bits(x.mPosition.z));
            Show(x.mArmy);Show(x.mHero);
        }
    }
    auto* a=s.mEntities->Find(EntId{0x5ff00000});
    Verify(a && actor->CurrentPose() && U(actor->CurrentPose()->mBoneCount)==d.bones);
    auto state=[&] {
        for (U i=0;i<d.bones;++i) Show(actor->CurrentPose()->Bone(i)->mFlags);
        Show(s.mDirty.mPrev==&a->mDirty);
        Sounds(a->mVariable.mStrings);
    };
    state();
    for (auto* step:d.steps) {
        auto previous=a->mVariable.mStrings;
        a->mDirty.Unlink();
        freshscript::Probe(s.mLua,step);
        Show(previous==a->mVariable.mStrings);
        Sounds(previous);
        state();
    }
}
} // namespace entitymarkers

int main(int argc,char** argv) {
    return freshscript::Cases<entitymarkers::Trial,entitymarkers::Bindings>(argc,argv,entitymarkers::Play);
}
