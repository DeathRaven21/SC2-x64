#include "UnitBlueprint.h"
#include "GameRules.h"
#include "PrefetchSet.h"
#include "RandomStream.h"
#include <limits>

namespace Moho {
namespace {
// 0x1527718, in ERuleBPUnitMovementType order. The parallel flags array
// at 0x18ca4e8 is zero-filled. Reject out-of-range indices before lookup.
std::uint8_t Occupancy(ERuleBPUnitMovementType motion) {
    static constexpr std::uint8_t caps[]={0,1,16,8,1,12,3,9,9,9,0};
    return unsigned(motion)<sizeof caps ? caps[unsigned(motion)] : 0;
}

RResId MeshPath(const RResId& mesh,const std::string& source) {
    return mesh.mName.empty() ? mesh :
        RResId(ResolveResourcePath(mesh.mName.c_str(),source.c_str()).c_str());
}
} // namespace

RUnitBlueprint::RUnitBlueprint(const std::string& name,ISpec* spec)
    : REntityBlueprint(name,spec),mAnimTree(name,spec) {
    mCollisionTestType=COLLISIONTEST_Unit;
    mLifeBarRender=true;
    auto* rules=dynamic_cast<RRuleGameRules*>(spec);
    mBuild.mExcludedBuildModifiers.mHelper.mRules=rules;
    mEconomy.mBuildable.mHelper.mRules=rules;
}

gpg::RType* RUnitBlueprint::GetClass() const { return gpg::RTYPE_Of<RUnitBlueprint>(); }
gpg::RRef RUnitBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }
gpg::RType* RUnitBlueprintTransport::GetClass() const { return gpg::RTYPE_Of<RUnitBlueprintTransport>(); }
gpg::RRef RUnitBlueprintTransport::GetDerivedObjectRef() { return {this,GetClass()}; }
gpg::RType* RUnitBlueprintBuild::GetClass() const { return gpg::RTYPE_Of<RUnitBlueprintBuild>(); }
gpg::RRef RUnitBlueprintBuild::GetDerivedObjectRef() { return {this,GetClass()}; }

void RUnitBlueprintPhysics::PostLoad(RUnitBlueprint& unit) {
    if (mMaxSpeed==0) mMotionType=RULEUMT_None;
    else if (mMaxSpeedReverse<0) mMaxSpeedReverse=mMaxSpeed;
    if (mAttackElevation==0) mAttackElevation=mElevation;
    auto& main=unit.mFootprint;
    auto& alt=unit.mAltFootprint;
    if (mMotionType!=RULEUMT_None) {
        main.mOccupancyCaps=Occupancy(mMotionType);
        main.mFlags=0;
        if (main.mOccupancyCaps&15) {
            mFootprint=unit.mSpec->ClosestFootprint(main,unit.mBlueprintId.c_str());
            if (mFootprint) main=*mFootprint;
        }
        if (mAltMotionType==RULEUMT_None) {
            mAltFootprint=mFootprint;
            alt=main;
        } else {
            alt.mOccupancyCaps=Occupancy(mAltMotionType);
            alt.mFlags=0;
            // The second lookup is gated on the updated primary footprint.
            if (main.mOccupancyCaps&15) {
                mAltFootprint=unit.mSpec->ClosestFootprint(alt,unit.mBlueprintId.c_str());
                if (mAltFootprint) alt=*mAltFootprint;
                else {
                    mAltFootprint=mFootprint;
                    alt=main;
                }
                if (mAltMotionType==RULEUMT_Jump) alt.mMaxSlope=0;
            }
        }
    } else {
        main.mOccupancyCaps=std::uint8_t(mBuildOnLayerCaps);
        if ((main.mOccupancyCaps&LAYER_Seabed) && main.mMaxWaterDepth==0)
            main.mMaxWaterDepth=std::numeric_limits<float>::max();
    }
    if (!(mSkirtOffsetX<0)) mSkirtOffsetX=0;
    if (!(mSkirtOffsetZ<0)) mSkirtOffsetZ=0;
    if (main.mSizeX>mSkirtSizeX) mSkirtSizeX=float(main.mSizeX);
    if (main.mSizeZ>mSkirtSizeZ) mSkirtSizeZ=float(main.mSizeZ);
    if (mCatchUpAcc==0) mCatchUpAcc=mMaxBrake>mMaxAcceleration ? mMaxBrake : mMaxAcceleration;
    if (mBackUpDistance<0) mBackUpDistance=unit.mSizeZ*3.f;
}

void RUnitBlueprintAir::PostLoad(const RUnitBlueprint& unit) {
    if (unit.mPhysics.mMotionType==RULEUMT_Air) mCanFly=true;
    if (mMaxAirspeed==0 && mCanFly) mMaxAirspeed=unit.mPhysics.mMaxSpeed;
    if (mMinAirspeed==0) mMinAirspeed=mMaxAirspeed;
    if (mStartTurnDistance==0) mStartTurnDistance=unit.mSizeZ*3.f;
}

void RUnitBlueprint::FinishLoading() {
    mPhysics.PostLoad(*this);
    mAir.PostLoad(*this);
    auto& mesh=mDisplay.mMeshBlueprint;
    if (mSpec->ResolveName(mSource)) {
        std::string path=mesh.mName;
        if (mSpec->ResolveName(path)) mesh.Assign(path.c_str());
    }
    mesh=MeshPath(mesh,mSource);
    if (mDisplay.mIconName.mName.empty()) mDisplay.mIconName.Assign(mBlueprintId.c_str());

    mResolvedWeapons.clear();
    if (mWeapons.empty()) return;
    auto* rules=dynamic_cast<RRuleGameRules*>(mSpec);
    if (!rules) throw std::runtime_error("unit weapon lookup requires game rules");
    for (const auto& id:mWeapons)
        if (auto* weapon=rules->FindWeapon(id)) mResolvedWeapons.push_back(weapon);
}

void RUnitBlueprint::PostLoad() {
    REntityBlueprint::PostLoad();
    FinishLoading();
}

void RUnitBlueprint::PostLoad(ResourceFactoryHost& host,BatchTextureCache& cache) {
    REntityBlueprint::PostLoad(host,cache);
    FinishLoading();
}

RResId RUnitBlueprint::ChooseMesh(CMersenneTwister* random) const {
    const auto& choices=mDisplay.mMeshBlueprintVarieties;
    if (random && !choices.empty()) {
        const auto index=random->Integer(0,unsigned(choices.size()));
        if (!choices[index].mName.empty()) return MeshPath(choices[index],mSource);
    }
    return mDisplay.mMeshBlueprint;
}

gpg::Rect2f RUnitBlueprint::SkirtBounds(SCoordsVec2 center) const {
    const auto cell=SOCellPos::FromCenter(center,mFootprint.mSizeX,mFootprint.mSizeZ);
    const auto& p=mPhysics;
    float x=float(cell.x),z=float(cell.z);
    float width=float(mFootprint.mSizeX),depth=float(mFootprint.mSizeZ);
    if (p.mSkirtSizeX!=0) { x+=p.mSkirtOffsetX; width=p.mSkirtSizeX; }
    if (p.mSkirtSizeZ!=0) { z+=p.mSkirtOffsetZ; depth=p.mSkirtSizeZ; }
    return {x,z,x+width,z+depth};
}

gpg::Rect2i RUnitBlueprint::FootprintBounds(SCoordsVec2 center) const {
    return mFootprint.Bounds(center);
}
} // namespace Moho
