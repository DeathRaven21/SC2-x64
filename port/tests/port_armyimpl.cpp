#include "armyimpl_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Sim.h"
#include "gpg/Archive.h"

namespace armyimpl {
using namespace Moho;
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
