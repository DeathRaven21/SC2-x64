#include "EntityIntel.h"
#include "AiReconDB.h"
#include "BoundsTree.h"
#include "Sim.h"
#include "SimArmy.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
gpg::Vector3 Loaded(const gpg::Vector3& p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}
bool FlagType(EIntel type) { return unsigned(type)-9<5; }
} // namespace

CIntelPosHandle::CIntelPosHandle(std::shared_ptr<CIntelGrid> grid,unsigned radius)
    : mRadius(radius),mGrid(std::move(grid)) {}

CIntelPosHandle::~CIntelPosHandle() { Disable(); }
void CIntelPosHandle::Add() {
    if (mActive && mRadius && mGrid) mGrid->Add(mCenter,mRadius);
}
void CIntelPosHandle::Remove() {
    if (!mActive || !mRadius || !mGrid) return;
    if (mDelay>0) mGrid->DelayRemoval(mCenter,mRadius,mDelay);
    else mGrid->Remove(mCenter,mRadius);
}
void CIntelPosHandle::Enable() {
    if (mActive) return;
    mActive=true;
    Add();
}
void CIntelPosHandle::Disable() {
    if (!mActive) return;
    Remove();
    mActive=false;
}

void CIntelPosHandle::Set(const Vec& p,unsigned radius) {
    if (!draw::CompareVectorBytes(p,mCenter) && mRadius==radius) return;
    Remove();
    mCenter=Loaded(p);
    mRadius=radius;
    Add();
}
void CIntelPosHandle::Move(const Vec& p,int tick) {
    if (!mActive) {
        mCenter=Loaded(p);
        return;
    }
    // 0x13b6794 contains the single-precision constant 0.333, multiplied
    // by the unsigned radius on the x87 stack before rounding to float.
    float threshold=float(double(mRadius)*double(0.333f));
    auto d=p-mCenter;
    float distance=d.x*d.x+d.z*d.z+d.y*d.y;
    if (distance>=threshold*threshold || int(unsigned(tick)-unsigned(mTick))>10) {
        mTick=tick;
        Set(p,mRadius);
    }
}
void CIntelPosHandle::Place(const Vec& p,int tick) {
    if (mActive) Set(p,mRadius);
    else mCenter=Loaded(p);
    mTick=tick;
}

CIntelCounterHandle::CIntelCounterHandle(Sim& sim,IAiReconDB& owner,EIntel type,unsigned radius)
    : CIntelPosHandle({},radius),mSim(&sim),mOwner(&owner),mType(type) {}
CIntelCounterHandle::~CIntelCounterHandle() { Disable(); }
void CIntelCounterHandle::Apply(bool add) {
    if (!mActive || !mRadius || !mSim || !mOwner) return;
    for (unsigned i=0;i<mSim->mArmies.size();++i) {
        auto* db=mSim->mArmies[i] ? mSim->mArmies[i]->GetRecon() : nullptr;
        if (!db || db==mOwner || (mOwner->Owner() && mOwner->Owner()->IsAlly(i))) continue;
        if (auto grid=db->Grid(mType)) {
            if (add) grid->Add(mCenter,mRadius);
            else grid->Remove(mCenter,mRadius);
        }
    }
}
void CIntelCounterHandle::Add() { Apply(true); }
void CIntelCounterHandle::Remove() { Apply(false); }

CIntel::CIntel(Sim& sim,IAiReconDB& owner,const RUnitBlueprintIntel& bp) {
    const unsigned radii[]={0,bp.mVisionRadius,bp.mWaterVisionRadius,bp.mRadarRadius,
        bp.mSonarRadius,bp.mOmniRadius,bp.mRadarStealthFieldRadius,bp.mSonarStealthFieldRadius,
        bp.mCloakFieldRadius};
    for (unsigned i=1;i<9;++i) if (radii[i]) Create(sim,owner,EIntel(i),radii[i]);
    SetAvailable(INTEL_Jammer,bp.mJammerBlips && bp.mJamRadius.mMax);
    SetAvailable(INTEL_Spoof,bp.mSpoofRadius.mMax!=0);
    SetAvailable(INTEL_Cloak,bp.mCloak);
    SetAvailable(INTEL_RadarStealth,bp.mRadarStealth);
    SetAvailable(INTEL_SonarStealth,bp.mSonarStealth);
}
void CIntel::Create(Sim& sim,IAiReconDB& owner,EIntel type,unsigned radius) {
    if (type>=INTEL_Vision && type<=INTEL_Omni)
        mSensors[type]=std::make_unique<CIntelPosHandle>(owner.Grid(type),radius);
    else if (type>=INTEL_RadarStealthField && type<=INTEL_CloakField)
        mSensors[type]=std::make_unique<CIntelCounterHandle>(sim,owner,type,radius);
    else if (type!=INTEL_Spoof) SetAvailable(type,true);
}

void CIntel::SetAvailable(EIntel t,bool available) {
    if (FlagType(t)) mFlags[t-9].available=available;
}
bool CIntel::Enabled(EIntel t) const {
    if (FlagType(t)) return mFlags[t-9].available && mFlags[t-9].enabled;
    return unsigned(t)<9 && mSensors[t] && mSensors[t]->mActive;
}
void CIntel::Enable(EIntel t) {
    if (FlagType(t)) {
        if (mFlags[t-9].available) mFlags[t-9].enabled=true;
    } else if (unsigned(t)<9 && mSensors[t]) mSensors[t]->Enable();
}
void CIntel::Disable(EIntel t) {
    if (FlagType(t)) {
        if (mFlags[t-9].available) mFlags[t-9].enabled=false;
    } else if (unsigned(t)<9 && mSensors[t]) mSensors[t]->Disable();
}
void CIntel::SetRadius(EIntel t,unsigned radius) {
    if (unsigned(t)<9 && mSensors[t]) mSensors[t]->Set(mSensors[t]->mCenter,radius);
}
unsigned CIntel::Radius(EIntel t) const {
    return unsigned(t)<9 && mSensors[t] ? mSensors[t]->mRadius : 0;
}
void CIntel::SetDelay(EIntel t,float delay) {
    if (unsigned(t)<9 && mSensors[t]) mSensors[t]->mDelay=delay;
}
float CIntel::Delay(EIntel t) const {
    return unsigned(t)<9 && mSensors[t] ? mSensors[t]->mDelay : 0;
}
void CIntel::Add() {
    for (auto& h:mSensors) if (h) h->Add();
}
void CIntel::Move(const gpg::Vector3& p,int tick) {
    for (auto& h:mSensors) if (h) h->Move(p,tick);
}
void CIntel::Place(const gpg::Vector3& p,int tick) {
    for (auto& h:mSensors) if (h) h->Place(p,tick);
}
} // namespace Moho
