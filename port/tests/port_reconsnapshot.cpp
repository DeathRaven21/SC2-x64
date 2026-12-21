#include "../src/moho/AiReconDB.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitMotion.h"
#include "reconsnapshot_fixture.h"

namespace snapshot {
using namespace Moho;
void Test(Case c) {
    CArmyImpl army;
    army.mConstant.mIndex=c.viewer;
    CAiReconDBImpl db;
    db.mArmy=&army;
    Unit unit;
    CUnitMotion motion(unit);
    unit.mUnitMotion=c.mobile?&motion:nullptr;
    unit.mUnknown1A1=c.destroyed;
    unit.mVariable.mUnknown115=c.dead;
    auto old=std::make_shared<CAniPose>(),now=std::make_shared<CAniPose>();
    auto previous=std::make_shared<CAniPose>(),current=std::make_shared<CAniPose>();
    if (c.actor) unit.mActor=std::make_unique<CAniActor>(current,previous);
    // Only ownership and identity are inspected. No SCM resource is dereferenced.
    auto mesh1=std::make_shared<int>(),mesh2=std::make_shared<int>();
    auto& v=unit.mVariable;
    v.mMesh=reinterpret_cast<RMeshBlueprint*>(mesh1.get());
    v.mScmResource=std::shared_ptr<RScmResource>(mesh1,reinterpret_cast<RScmResource*>(mesh1.get()));
    auto h=c.Health(0),m=c.Health(1),progress=c.Health(2);
    std::memcpy(&v.mUnknown1C[0],&h,4);std::memcpy(&v.mUnknown1C[1],&m,4);
    std::memcpy(&v.mUnknown64,&progress,4);
    ReconBlip b;
    b.mUnitConstant.mUnknown0C=c.fake;
    if (!c.missing) b.mSource.Set(&unit);
    b.mPerArmy.resize(3);
    auto& info=b.mPerArmy[c.viewer];
    info.mVisible=true;
    info.mFlags=c.flags;
    info.mMesh=reinterpret_cast<RMeshBlueprint*>(mesh2.get());
    info.mScmResource=std::shared_ptr<RScmResource>(mesh2,reinterpret_cast<RScmResource*>(mesh2.get()));
    info.mPoses={old,now};
    info.mDead=!c.dead;
    db.mBlips.emplace(9,&b);
    db.RefreshIntel();
    std::printf("%u",c.trial);
    for (const auto& i:b.mPerArmy) {
        Show(i.mVisible); Show(i.mFlags);
        Show(!i.mMesh?0:i.mMesh==v.mMesh?1:2);
        Show(!i.mScmResource?0:i.mScmResource==v.mScmResource?1:2);
        for (const auto& p:i.mPoses) Show(!p?0:p==old?3:p==now?4:p==previous?5:6);
        Show(Bits(i.mHealth)); Show(Bits(i.mMaxHealth)); Show(Bits(i.mBuildProgress)); Show(i.mDead);
    }
    for (auto n:{mesh1.use_count(),mesh2.use_count(),old.use_count(),now.use_count(),previous.use_count(),current.use_count()})
        Show(U(n));
    std::puts("");
    unit.mUnitMotion=nullptr;
}
} // namespace snapshot
int main(int argc,char** argv) {
    using namespace snapshot;
    for (U i=0;i<U(argc>1?std::atoi(argv[1]):768);++i) Test({i});
}
