#include "Unit.h"
#include "NavigationAgent.h"
#include "UnitBlueprint.h"
#include <stdexcept>

namespace Moho {
namespace {
float Mass(const Unit& u) {
    auto& b=*u.GetUnitBlueprint();
    return b.mAverageDensity*b.mSizeZ*b.mSizeY*b.mSizeX;
}
} // namespace

float Unit::TransportLoad() {
    if (!mTransport) return 1;
    if (mTransportLoad<0) {
        float self=Mass(*this);
        if (self>0) {
            float carried=0;
            for (const auto& link:mAttachedEntities) {
                auto* e=link.Get();
                if (auto* child=e ? e->AsUnit():nullptr) carried+=Mass(*child);
            }
            mTransportLoad=(carried+self)/self;
        }
    }
    return mTransportLoad;
}

void Unit::UpdateSpeed() {
    if (!HasUnitMotion()) return;
    auto& bp=*GetUnitBlueprint();
    float factor=GetAttributes().mValues[2];
    float speed;
    if (bp.mAir.mCanFly) {
        float unloaded=bp.mAir.mMaxAirspeed*factor;
        speed=float(double(unloaded)/TransportLoad());
    } else speed=bp.mPhysics.mMaxSpeed*factor;
    auto* a=mNavigationAgent;
    if (!a) {
        mGuardState->goalMargin=speed;
        return;
    }
    auto& steering=a->mSteering;
    auto group=a->mGroup.lock();
    float scale=1;
    if (group) {
        auto& slots=group->mState.mSlots;
        if (steering.mGroupIndex>=slots.size()) throw std::logic_error("missing navigation group slot");
        scale=slots[steering.mGroupIndex].mUnknown2C;
    }
    mGuardState->goalMargin=scale*speed;
    if (mUnknown9AF) {
        steering.mUnknown08=speed;
        steering.mMaxSpeed=steering.mUnknown0C*speed;
        if (group) group->mFlags|=0x10;
        steering.mUnknown1C=bp.mAir.mTurnSpeed;
        steering.mTurnRate=steering.mUnknown20*steering.mUnknown1C;
    }
}
} // namespace Moho
