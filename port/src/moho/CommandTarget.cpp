#include "CUnitCommand.h"
#include "BoundsReflect.h"
#include "BoundsTree.h"
#include "EntityDB.h"
#include "GameRules.h"
#include "ReconBlip.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"
#include <climits>

namespace Moho {
namespace {
gpg::Vector3 Copy(gpg::Vector3 p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}
std::int16_t CellCoord(float v) {
    // CVTTSS2SI gives INT_MIN on overflow or an unordered argument.
    return std::int16_t(v>=-2147483648.f && v<2147483648.f ? int(v) : INT_MIN);
}
} // namespace

bool EntityDB::Index(Entity& e) {
    return mEntities.emplace(e.mConstant.mEntity.value,&e).second;
}
void EntityDB::Unindex(Entity& e) {
    auto it=mEntities.find(e.mConstant.mEntity.value);
    if (it!=mEntities.end() && it->second==&e) mEntities.erase(it);
}

bool ReconBlip::SelectTargetBone(int& index) const {
    if (auto* source=mSource.Get()) return source->SelectTargetBone(index);
    index=-1;
    return true;
}

gpg::Vector3 ReconBlip::TargetPosition(int index) const {
    if (auto* source=mSource.Get()) return mOffset+source->TargetPosition(index);
    auto p=WorldPose(-1).position;
    if (auto* bp=mConstant.mBlueprint) p.y+=bp->mCollisionOffsetY+bp->mSizeY*.5f;
    return p;
}

SCommandTarget::SCommandTarget(Entity* entity)
    : mType(STITARGET_Entity),mEntity(entity) {
    if (entity) {
        mPosition=Copy(entity->mVariable.mTransform28.position);
        if (entity->mSim) CheckMobile(*entity->mSim);
    }
    SelectTargetBone();
}

SCommandTarget::SCommandTarget(gpg::Vector3 p)
    : mType(STITARGET_Position),mPosition(Copy(p)) {}

SCommandTarget::SCommandTarget(const SSTITarget& src,Sim& sim) {
    if (src.mType==STITARGET_Entity)
        *this=SCommandTarget(sim.mEntities ? sim.mEntities->Find(src.mEntity):nullptr);
    else if (src.mType==STITARGET_Position)
        *this=SCommandTarget(src.mPosition);
    CheckMobile(sim);
}

bool SCommandTarget::operator==(const SCommandTarget& other) const {
    return mType==other.mType && mEntity.Get()==other.mEntity.Get() &&
           (mType!=STITARGET_Position || !draw::CompareVectorBytes(mPosition,other.mPosition));
}

SCommandTarget& SCommandTarget::operator=(const SCommandTarget& other) {
    mType=other.mType;
    mEntity=other.mEntity;
    mPosition=Copy(other.mPosition);
    mBone=other.mBone;
    mMobile=other.mMobile;
    return *this;
}

SSTITarget SCommandTarget::Snapshot() const {
    SSTITarget out{STITARGET_None,{0xf0000000u},{}};
    if (mType==STITARGET_Entity) {
        out.mType=STITARGET_Entity;
        if (auto* e=mEntity.Get()) out.mEntity=e->mConstant.mEntity;
    } else if (mType==STITARGET_Position) {
        out.mType=STITARGET_Position;
        out.mPosition=Copy(mPosition);
    }
    return out;
}

void SCommandTarget::CheckMobile(const Sim& sim) {
    if (auto* e=mEntity.Get(); e && e->mConstant.mBlueprint && sim.mRules) {
        auto& c=sim.mRules->LookupCategory("MOBILE");
        mMobile=c.mSet.Contains(unsigned(e->mConstant.mBlueprint->mBlueprintOrdinal));
    }
}

void SCommandTarget::SelectTargetBone() {
    if (auto* e=mEntity.Get()) {
        if (auto* unit=e->AsUnit()) unit->SelectTargetBone(mBone);
        else if (auto* blip=e->AsBlip()) blip->SelectTargetBone(mBone);
    }
}

bool SCommandTarget::IsValid() const {
    if (mType==STITARGET_Position) return true;
    if (mType!=STITARGET_Entity) return false;
    auto* e=mEntity.Get();
    if (!e) return false;
    if (auto* u=e->AsUnit()) return !u->IsDead();
    auto* b=e->AsBlip();
    return !b || !b->mVariable.mUnknown115;
}

gpg::Vector3 SCommandTarget::Position(bool origin) const {
    if (mType==STITARGET_Position) return Copy(mPosition);
    if (auto* e=mEntity.Get(); mType==STITARGET_Entity && e) {
        if (auto* u=e->AsUnit()) return origin ? Copy(u->GetPosition()) : u->TargetPosition(mBone);
        if (auto* b=e->AsBlip()) return origin ? Copy(b->mVariable.mTransform28.position) : b->TargetPosition(mBone);
        return Copy(e->WorldPose(-1).position);
    }
    return InvalidVector3f();
}

SOCellPos SCommandTarget::Cell() const {
    if (mType!=STITARGET_Position && (mType!=STITARGET_Entity || !mEntity.Get())) return {-1,-1};
    auto p=Position(true);
    return {CellCoord(p.x),CellCoord(p.z)};
}

gpg::Rect2i SCommandTarget::Bounds() const {
    if (mType==STITARGET_Position) return SOCellPos::Bounds({mPosition.x,mPosition.z},1,1);
    if (auto* e=mEntity.Get(); mType==STITARGET_Entity && e && e->mConstant.mBlueprint) {
        auto& bp=*e->mConstant.mBlueprint;
        auto p=e->WorldPose(-1).position;
        auto& f=e->mVariable.mUnknown117 ? bp.mAltFootprint : bp.mFootprint;
        return f.Bounds(SCoordsVec2{p.x,p.z});
    }
    return {};
}

Entity* SCommandTarget::Resolve() const {
    auto* e=mEntity.Get();
    if (e) if (auto* b=e->AsBlip()) return b->mSource.Get();
    return e;
}

bool SCommandTarget::SameEntity(const SCommandTarget& other) const {
    auto* a=mEntity.Get();
    auto* b=other.mEntity.Get();
    return a && b && a->mConstant.mEntity.value==b->mConstant.mEntity.value;
}
bool SCommandTarget::IsMobile() const { return mEntity.Get() && mMobile; }
bool SCommandTarget::LostOrDead() const {
    if (!mEntity.Get()) return false;
    auto* e=Resolve();
    return !e || e->mVariable.mUnknown115;
}
bool SCommandTarget::IsAir() const {
    auto* e=Resolve();
    return e && e->mVariable.mLayer==LAYER_Air;
}

bool CUnitCommand::IsNonModuleFactoryBuild() const {
    if (mVariable.mType!=UNITCOMMAND_BuildFactory || !mConstant.mBlueprint || !mSim || !mSim->mRules)
        return false;
    const auto& category=mSim->mRules->LookupCategory("UPGRADEMODULE");
    return !category.mSet.Contains(unsigned(mConstant.mBlueprint->mBlueprintOrdinal));
}
} // namespace Moho
