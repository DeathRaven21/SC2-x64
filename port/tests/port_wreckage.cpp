#include "wreck_session.h"

namespace wreckage {
static void Play(Sim& s,const Trial& d) {
    using armycreate::Show;
    Install(s,d);
    auto* factory=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(0));
    Verify(factory);
    VTransform origin{{1,0,0,0},{d.x,d.spawnHeight,d.z}};
    auto* actor=s.mSpawn->CreateUnit({*s.mArmies.at(0),*factory,origin,int(d.Layer())});
    Verify(actor);
    freshscript::Model mesh(actor,"/test/mesh.scm");
    freshscript::Probe(s.mLua,d.probe);
    auto* e=s.mEntities->Find(EntId{0x2ff00000});
    Verify(bool(e)!=d.NoWreck());
    Show(ActivePropInstances());
    if (!e) return;
    auto* p=e->AsProp();
    Verify(p && p->mArmy==actor->mArmy);
    Show(p->mConstant.mEntity.value);
    Show(U(p->mBoundedHandle));Show(U(p->mPriority));Show(U(p->mPriorityTick));
    auto& v=p->mVariable;
    Show(U(v.mLayer));Show(U(p->mUnknown244));Show(U(v.mVisibility));
    for (auto x:{p->mReclaimMass,p->mReclaimEnergy,p->mReclaimTime,
                v.mUnknown1C[0],v.mUnknown1C[1],v.mUnknown0C.x,v.mUnknown0C.y,v.mUnknown0C.z})
        Show(mapcosts::Bits(x));
    U pose[7],bounds[6];
    std::memcpy(pose,&v.mTransform28,sizeof pose);
    std::memcpy(bounds,&p->mSpatial->bounds,sizeof bounds);
    for (auto word:pose) Show(word);
    for (auto word:bounds) Show(word);
}
} // namespace wreckage

int main(int argc,char** argv) {
    wreckage::Source(argc,argv);
    return freshscript::Cases<wreckage::Trial,wreckage::Forms>(argc,argv,wreckage::Play);
}
