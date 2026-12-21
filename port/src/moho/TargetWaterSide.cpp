#include "CUnitCommand.h"
#include "ReconBlip.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include <vector>

namespace Moho {
namespace {
float Surface(const Entity& e) {
    return e.mSim && e.mSim->mMap ? e.mSim->mMap->WaterElevation() : -10000.f;
}
bool Matches(float y,float surface,TargetWaterSide side) {
    return side==TargetWaterSide::Above ? y>surface : y<surface;
}
} // namespace

bool Unit::SelectTargetBone(int& index,TargetWaterSide side) const {           // 0x79e640, 0x79e810
    index=-1;
    const float surface=Surface(*this);
    auto* bp=GetUnitBlueprint();
    unsigned n=bp ? unsigned(bp->mAI.mTargetBones.size()) : 0;
    if (!n) return Matches(GetPosition().y,surface,side);

    // The result indexes the blueprint's list of named target bones.
    // A failed search must not consume a word of the simulation RNG.
    std::vector<int> candidates;
    for (unsigned i=0;i<n;++i)
        if (Matches(TargetPosition(int(i)).y,surface,side)) candidates.push_back(int(i));
    if (candidates.empty() || !mSim || !mSim->mRandom) return false;
    index=candidates[mSim->mRandom->mTwister.Integer(0,unsigned(candidates.size()))];
    return true;
}

bool ReconBlip::SelectTargetBone(int& index,TargetWaterSide side) const {      // 0x67bfc0, 0x67c040
    if (auto* source=mSource.Get()) return source->SelectTargetBone(index,side);
    index=-1;
    // The lost-contact path tests COMISS followed by JBE. Its below-water
    // result includes equality and unordered comparisons (0x67c09e).
    bool above=mVariable.mTransform28.position.y>Surface(*this);
    return side==TargetWaterSide::Above ? above : !above;
}

void SCommandTarget::SelectTargetBone(TargetWaterSide side) {                // 0x6a0ef0, 0x6a0f50
    if (auto* e=mEntity.Get()) {
        if (auto* unit=e->AsUnit()) unit->SelectTargetBone(mBone,side);
        else if (auto* blip=e->AsBlip()) blip->SelectTargetBone(mBone,side);
    }
}
} // namespace Moho
