#include "motionser_fixture.h"
#include "../src/moho/UnitMotionArchive.h"
#include "../src/moho/UnitMotionTypes.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Unit.h"

namespace motionser {
using namespace Moho;
using namespace gpg;
struct Native {
    Unit actor,platform;
    CEconomy economy;
    RType* type;
    Native() {
        UNITMOTION_RegisterArchive();
        UNITMOTION_RegisterArchive();
        SER_RunHelpers();
        type=RTYPE_Of<CUnitMotion>();
        Check(type && type->mSize==sizeof(CUnitMotion) && type->mSerLoadConstruct);
        std::puts(type->GetName());
    }
    template<class T> static void Field(T& value,T expected,bool read) {
        if (read) Check(value==expected);
        else value=expected;
    }
    void Values(CUnitMotion& m,const Data& d,bool read) {
        if (d.Defaults()) {
            Check(!m.mUnit && !m.mRaisedPlatform.Get() && !m.mRequest);
            Check(m.mGroundNormal.y==1 && m.mSurfaceOffset==0 && m.mUnknown5C==std::numeric_limits<float>::infinity());
            Check(m.mHorizontal==HorizontalMotion::Stopped && m.mUnknown90 && m.mCircleRadiusScale==1 && !m.mUnknownB0);
            Check(m.mTransitionStart.rotation.w==1 && m.mTransitionEnd.rotation.w==1);
            Check(m.mGravityOverride==std::numeric_limits<float>::max());
            return;
        }
        Field(m.mUnit,d.Unit()?&actor:nullptr,read);
        Unit* raised=d.Platform()==1?&actor:d.Platform()==2?&platform:nullptr;
        if (read) Check(m.mRaisedPlatform.Get()==raised);
        else m.mRaisedPlatform.Set(raised);
        auto vector=[&](Vector3& v,U offset) {
            Field(v.x,d.Real(offset),read);
            Field(v.y,d.Real(offset+4),read);
            Field(v.z,d.Real(offset+8),read);
        };
        auto pose=[&](VTransform& v,U offset) {
            auto& q=v.rotation;
            Field(q.w,d.Real(offset),read);
            Field(q.x,d.Real(offset+4),read);
            Field(q.y,d.Real(offset+8),read);
            Field(q.z,d.Real(offset+12),read);
            vector(v.position,offset+16);
        };
        Field(m.mFuelUseTime,d.Real(4),read);
        Field(m.mGroundHeight,d.Real(8),read);
        vector(m.mGroundNormal,0xc);
        vector(m.mDestination,0x18);
        vector(m.mDirection,0x24);
        vector(m.mVelocity,0x30);
        vector(m.mPreviousVelocity,0x3c);
        U k=0x48;
        for (float* value:{&m.mVerticalOffset,&m.mSurface,&m.mTargetAltitude,&m.mSurfaceOffset,
                           &m.mDiveSpeed,&m.mUnknown5C,&m.mJumpHeight,&m.mVerticalSpeed}) {
            Field(*value,d.Real(k),read);
            k+=4;
        }
        vector(m.mDiveTilt,0x68);
        Field(m.mTargetLayer,ELayer(d.Integer(0x74)),read);
        Field(m.mState,MotionState(d.Integer(0x78)),read);
        Field(m.mHorizontal,HorizontalMotion(d.Integer(0x7c)),read);
        Field(m.mVertical,VerticalMotion(d.Integer(0x80)),read);
        Field(m.mTurn,TurnMotion(d.Integer(0x84)),read);
        Field(m.mCarrierApproach,d.Integer(0x88),read);
        k=0x8c;
        for (bool* flag:{&m.mUnknown8C,&m.mUnknown8D,&m.mUnknown8E,&m.mCircleReverse,
                         &m.mUnknown90,&m.mTurningToTarget,&m.mUnknown92}) Field(*flag,d.Flag(k++),read);
        Field(m.mCircleElevation,d.Real(0x94),read);
        Field(m.mCircleRadiusScale,d.Real(0x98),read);
        Field(m.mRandomElevationOffset,d.Real(0x9c),read);
        k=0xa0;
        for (int* slot:{&m.mFlightMode,&m.mFlightTimer,&m.mTurnTicks,&m.mLastIdleTick,&m.mUnknownB0}) {
            Field(*slot,d.Integer(k),read);
            k+=4;
        }
        vector(m.mPriorAirVelocity,0xb4);
        vector(m.mRoll,0xc0);
        vector(m.mRollVelocity,0xcc);
        vector(m.mNormalOffsetD8,0xd8);
        vector(m.mWobbleVelocity,0xe4);
        vector(m.mWobbleTarget,0xf0);
        vector(m.mAirForce,0xfc);
        vector(m.mAngularMomentum,0x108);
        vector(m.mRequestedForce,0x114);
        Field(m.mTransitionTick,d.Real(0x128),read);
        pose(m.mTransitionStart,0x12c);
        pose(m.mTransitionEnd,0x148);
        for (U j=0;j<3;++j) Field(m.mEconomyValue[j],d.Real(0x168+4*j),read);
        vector(m.mBallisticImpulse,0x1d8);
        Field(m.mGravityOverride,d.Real(0x1e4),read);
        if (!read && d.Request()) m.mRequest=std::make_unique<CEconRequest>(economy,SEconValue{});
        Check(bool(m.mRequest)==d.Request());
        if (m.mRequest) for (U j=0;j<3;++j) {
            Field(m.mRequest->mRequested[j],d.Real(0x1e8+4*j),read);
            Field(m.mRequest->mAvailable[j],d.Real(0x1f4+4*j),read);
        }
    }
    void Save(FILE* file,U i) {
        Data d{i};
        CUnitMotion m;
        Values(m,d,false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(REF_MakeDynamic(&actor));
        a.PreRegisterOwned(REF_MakeDynamic(&platform));
        auto ref=REF_MakeDynamic(&m);
        RRef owner{};
        if (d.Direct()) {
            a.PreRegisterOwned(ref);
            type->mSerSave(&a,&m,0,&owner);
        } else a.WritePointer(ref,kTrackOwned,&owner);
    }
    void Load(FILE* file,U i) {
        Data d{i};
        Check(economy.mRequests.Empty());
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(REF_MakeDynamic(&actor));
        a.PreRegister(REF_MakeDynamic(&platform));
        std::unique_ptr<CUnitMotion> m;
        if (d.Direct()) {
            RRef owner{};
            SerConstructResult result;
            type->mSerLoadConstruct(&a,0,&owner,&result);
            Check(result.mObj && result.mType==type && result.mState==kTrackUnowned);
            m.reset(static_cast<CUnitMotion*>(result.mObj));
            a.PreRegister(REF_MakeDynamic(m.get()));
            type->mSerLoad(&a,m.get(),0,&owner);
        } else archive_fields::TransferOwned(a,m);
        Check(m!=nullptr);
        Values(*m,d,true);
        m.reset();
        Check(!static_cast<IUnit&>(actor).mWeakHead && !static_cast<IUnit&>(platform).mWeakHead);
    }
};
} // namespace motionser
int main(int argc,char** argv) {
    return entityser::Run<motionser::Native>(argc>1?std::atoi(argv[1]):1024);
}
