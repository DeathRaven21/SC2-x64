#include "armyimpl_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/ResearchTask.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Sim.h"
#include "gpg/Archive.h"

namespace armyimpl {
using namespace Moho;
template<class Base> struct Owner final : Base {
    U& calls;
    explicit Owner(U& n):calls(n) {}
    ~Owner() override { ++calls; }
};
void Owners(CArmyImpl& a) {
    U calls=0;
    a.mBrain=std::make_unique<Owner<CAiBrain>>(calls);
    a.mBrain.reset();Show(calls);
    calls=0;
    a.mReconOwner=std::make_unique<Owner<CAiReconDBImpl>>(calls);
    a.mReconOwner.reset();Show(calls);
    calls=0;
    gpg::DListNode ring;
    a.mEconomy=std::make_unique<CEconomy>();
    a.mEconomy->mRequests.MoveToTailOf(&ring);
    a.mEconomy.reset();Show(calls);
    Require(ring.Empty() && ring.mPrev==&ring);
    a.mQueueOwner=std::make_unique<CResearchQueue>(&a);
    a.mQueueOwner.reset();Show(calls);
    a.mDispatchOwner=std::make_unique<Owner<IResearchDispatch>>(calls);
    a.mDispatchOwner.reset();Show(calls);
    calls=0;
    a.mStats=std::make_unique<CArmyStats>();
    a.mStats.reset();Show(calls);
    a.mInfluenceOwner=std::make_unique<CInfluenceMap>();
    a.mInfluenceOwner.reset();Show(calls);
}
void Test(gpg::RType* type,U i) {
    alignas(CArmyImpl) unsigned char storage[sizeof(CArmyImpl)];
    using Make=gpg::RRef*(*)(gpg::RRef*,void*);
    gpg::RRef ref;
    if (i&1) reinterpret_cast<Make>(type->mFuncs[3])(&ref,storage);
    else ref=type->NewRef();
    Require(ref.mObj && ref.mType==type);
    auto& a=*static_cast<CArmyImpl*>(ref.mObj);
    auto& army=static_cast<SimArmy&>(a);
    Require(!army.GetSim() && !army.GetBrain() && !army.GetEconomy() && !army.GetStats());
    Require(!army.GetInfluenceMap() && !army.GetResearchDispatch() && !army.GetRecon());
    Require(!*army.GetCreateArgument() && army.mResearch.empty() && army.mResearchSync.empty());
    Require(army.mPlatoons.empty() && army.mUnitSets.empty());
    Owners(a);
    Case d(i);
    a.SetCreateArgument(d.argument);
    Require(d.argument==army.GetCreateArgument());
    a.SetFlag196(d.found);a.SetFlag194(d.set);
    a.SetNoRushMinutes(d.minutes);
    a.SetNoRushRadius(d.radius);
    a.SetNoRushOffset(d.x,d.z);
    a.mPathLand=d.caps[0];a.mPathSea=d.caps[1];a.mPathBoth=d.caps[2];
    Show(a.Flag196());Show(a.Flag194());Show(a.GetNoRushTicks());
    Show(Raw(a.mVariable.mUnknown170));Show(Raw(a.mVariable.mPoint174.x));Show(Raw(a.mVariable.mPoint174.y));
    Show(a.LandPathCap());Show(a.SeaPathCap());Show(a.CombinedPathCap());
    HeightMap terrain(d.w,d.h);
    STIMap map(terrain);
    CRandomStream random(d.seed);
    Sim sim;
    sim.mMap=&map;sim.mRandom=&random;
    a.mSim=&sim;
    Require(army.GetSim()==&sim);
    for (int trial=0;trial<5;++trial) {
        a.PickStartPosition();
        auto start=a.GetStartPosition();
        Show(Raw(start.x));Show(Raw(start.y));
    }
    std::puts(army.GetCreateArgument());
    if (i&1) reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(&a);
    else ref.Delete();
}
} // namespace armyimpl

int main(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):512;
    Moho::CArmyImpl::RegisterReflection();
    gpg::SER_RunHelpers();
    auto* type=bptest::Describe<Moho::CArmyImpl>();
    for (unsigned i=0;i<n;++i) armyimpl::Test(type,i);
}
