#include "UnitMotionArchive.h"
#include "UnitMotionTypes.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "SimEconomyArchive.h"
#include "Unit.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {            // 0x7b4750
    result->SetUnowned(REF_MakeDynamic(new CUnitMotion),0);
}
void UnsignedTick(ReadArchive& a,int& tick) {
    unsigned value;
    a.ReadUInt(&value);
    tick=static_cast<int>(value);
}
void UnsignedTick(WriteArchive& a,int tick) { a.WriteUInt(static_cast<unsigned>(tick)); }

// 0x7b4fb0 and 0x7b5710, including the late ground and ballistic fields.
// The request belongs to this component even when the economy's request
// ring encountered it before this owner.
template<class Archive>
void Fields(Archive* a,void* object,int,RRef*) {
    auto& m=*static_cast<CUnitMotion*>(object);
    TransferUnowned(*a,m.mUnit);
    Value(*a,m.mFuelUseTime);
    Value(*a,m.mUnknown8C);
    Field(*a,m.mDestination);
    Field(*a,m.mDirection);
    Field(*a,m.mVelocity);
    Field(*a,m.mPreviousVelocity);
    Value(*a,m.mVerticalOffset);
    Value(*a,m.mSurface);
    Value(*a,m.mTargetAltitude);
    Value(*a,m.mSurfaceOffset);
    Value(*a,m.mDiveSpeed);
    Value(*a,m.mJumpHeight);
    Value(*a,m.mVerticalSpeed);
    Value(*a,m.mUnknown5C);
    Field(*a,m.mDiveTilt);
    Field(*a,m.mTargetLayer);
    Field(*a,m.mState);
    Field(*a,m.mHorizontal);
    Field(*a,m.mVertical);
    Field(*a,m.mTurn);
    EnumField<EUnitMotionCarrierEvent>(*a,m.mCarrierApproach);
    Value(*a,m.mUnknown8D);
    Value(*a,m.mUnknown8E);
    Value(*a,m.mCircleReverse);
    Value(*a,m.mUnknown90);
    Value(*a,m.mTurningToTarget);
    Value(*a,m.mCircleElevation);
    Value(*a,m.mCircleRadiusScale);
    Value(*a,m.mRandomElevationOffset);
    EnumField<EAirCombatState>(*a,m.mFlightMode);
    Value(*a,m.mFlightTimer);
    UnsignedTick(*a,m.mTurnTicks);
    UnsignedTick(*a,m.mLastIdleTick);
    UnsignedTick(*a,m.mUnknownB0);
    Field(*a,m.mPriorAirVelocity);
    Field(*a,m.mRoll);
    Field(*a,m.mRollVelocity);
    Field(*a,m.mNormalOffsetD8);
    Field(*a,m.mWobbleVelocity);
    Field(*a,m.mWobbleTarget);
    Field(*a,m.mAirForce);
    Field(*a,m.mAngularMomentum);
    Field<WeakPtr<Unit>>(*a,m.mRaisedPlatform);
    Value(*a,m.mTransitionTick);
    Field(*a,m.mTransitionStart);
    Field(*a,m.mTransitionEnd);
    Value(*a,m.mUnknown92);
    TransferOwned(*a,m.mRequest);
    Field(*a,m.mEconomyValue);
    Value(*a,m.mGroundHeight);
    Field(*a,m.mGroundNormal);
    Field(*a,m.mRequestedForce);
    Field(*a,m.mBallisticImpulse);
    Value(*a,m.mGravityOverride);
}
} // namespace

void UNITMOTION_RegisterArchive() {
    Unit::RegisterReflection();
    ECON_RegisterSimArchive();
    UNITMOTION_RegisterEnums();
    SIM_RegisterEnums();
    static BlueprintType<CUnitMotion> type("CUnitMotion",".?AVCUnitMotion@Moho@@",nullptr);
    static SerConstructHelper<CUnitMotion> create(Construct,[](void* p){ delete static_cast<CUnitMotion*>(p); });
    static SerSaveLoadHelper<CUnitMotion> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
