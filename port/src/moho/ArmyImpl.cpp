#include "ArmyImpl.h"
#include "AiReconDB.h"
#include "ArmyStats.h"
#include "BlueprintType.h"
#include "CAiBrain.h"
#include "InfluenceMap.h"
#include "RandomStream.h"
#include "ResearchTask.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimArmyReflect.h"
#include "SimEconomy.h"
#include <stdexcept>

namespace Moho {
CArmyImpl::CArmyImpl()=default;

CArmyImpl::~CArmyImpl() {
    // The dispatch is still listening when the last queue notification is
    // delivered. The brain and map must outlive the army's dependent objects.
    mPlatoonOwners.clear();
    mPlatoons.clear();
    if (mQueueOwner) mQueueOwner->Clear();
    mResearchQueue=nullptr;
    mQueueOwner.reset();
    mResearchDispatch=nullptr;
    mDispatchOwner.reset();
    mUnitSets.clear();
    mInfluenceMap=nullptr;
    mInfluenceOwner.reset();
    mStats.reset();
    mResearchSync.clear();
    mResearch.clear();
    mEconomy.reset();
    mRecon=nullptr;
    mReconOwner.reset();
    mBrain.reset();
}

void CArmyImpl::SetNoRushMinutes(float minutes) {
    float ticks=minutes*600.f;
    mVariable.mUnknown16C=ticks>=-0x1p31f && ticks<0x1p31f ? int(ticks):INT32_MIN;
}

void CArmyImpl::PickStartPosition() {
    if (!mSim || !mSim->mMap || !mSim->mRandom)
        throw std::logic_error("army start selection requires map and simulation random stream");
    auto& stream=mSim->mRandom->mTwister;
    // 0x13b676c contains 0x2f4ccccc. Only the first scaled draw spills
    // to a float before multiplication by the map extent.
    auto sample=[&]() { return double(stream.Next())*0x1.999998p-33+0.1f; };
    float x=float(sample());
    double z=sample();
    SetStartPosition({x*float(mSim->mMap->Width()),float(z*mSim->mMap->Height())});
}

namespace {
void Describe(BlueprintType<CArmyImpl>& type) {                               // 0x80bd40
    type.Defaults();
    type.Base<SimArmy>();                                                     // 0x817800
}
}

void CArmyImpl::RegisterReflection() {
    ARMY_RegisterSim();
    static BlueprintType<CArmyImpl> type("CArmyImpl",".?AVCArmyImpl@Moho@@",Describe);
}
} // namespace Moho
