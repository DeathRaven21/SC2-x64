#include "AiPathOccupancy.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "EntitySpatial.h"
#include "RotationMath.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitLifecycle.h"
#include <cmath>

namespace Moho {
namespace {
bool Naval(const Unit& unit) { return unit.mLifecycle && unit.mLifecycle->mNaval; }
const UnitCacheFields& Cache(const Unit& unit) {
    static constexpr UnitCacheFields empty{};
    return unit.mLifecycle ? unit.mLifecycle->mInfoCache:empty;
}
bool SameFormation(const Unit& a,const Unit& b) {
    auto* first=Cache(a).mFormation;
    return first && first==Cache(b).mFormation;
}
bool Fixed(const Unit& u) { return u.HasState(UNITSTATE_Immobile) || u.HasState(UNITSTATE_Upgrading); }
bool GroundedAircraft(const Unit& u) {
    return u.GetUnitBlueprint()->mAir.mCanFly && u.mVariable.mLayer!=LAYER_Air;
}
gpg::Vector3 Direction(gpg::Vector3 v) {
    auto length=draw::Sqrt(v.z*v.z+v.y*v.y+v.x*v.x);
    return length>0 ? v*(1.f/float(length)):gpg::Vector3{};
}
gpg::Vector3 Heading(const Unit& u) {
    auto v=draw::RotationAxes(u.GetTransform().rotation).row[2];
    return Direction({v.x,0,v.z});
}
} // namespace

const Unit* FacingPriority(const Unit& a,const Unit& b) {
    auto ah=Heading(a),bh=Heading(b);
    auto ab=Direction(b.GetPosition()-a.GetPosition());
    auto ba=Direction(a.GetPosition()-b.GetPosition());
    float da=ab.y*ah.y+ab.z*ah.z+ab.x*ah.x;
    float db=ba.z*bh.z+ba.y*bh.y+ba.x*bh.x;
    if (!(da>0) && !(db>0)) return nullptr;
    return da>db ? &b:&a;
}

int PathUnitSize(const Unit& u) {
    return u.GetFootprint()->MaxDimension();
}

bool UnitHasPathPriority(const Unit& a,const Unit& b) {
    if (Fixed(a)) return true;
    if (Fixed(b)) return false;
    if (Naval(a)!=Naval(b)) return Naval(a);
    bool first=a.GetFootprint()->mFlags&1,second=b.GetFootprint()->mFlags&1;
    if (first!=second) return first;
    if (GroundedAircraft(a)) return true;
    if (GroundedAircraft(b)) return false;
    if (a.HasState(UNITSTATE_WaitingForTransport) && !b.HasState(UNITSTATE_WaitingForTransport)) return true;
    if (a.GuardTarget()==&b) return false;
    if (b.GuardTarget()==&a) return true;
    bool same=SameFormation(a,b);
    if (same) {
        if (a.mUnit890.Get()==&a) return true;
        if (a.mUnit890.Get()==&b) return false;
    }
    if (a.HasState(UNITSTATE_Moving)!=b.HasState(UNITSTATE_Moving))
        return !a.HasState(UNITSTATE_Moving);
    if (same) {
        auto& x=Cache(a);
        auto& y=Cache(b);
        if (x.mUnknown898!=y.mUnknown898) return int(x.mUnknown898)<int(y.mUnknown898);
        return x.mUnknown8A4<y.mUnknown8A4;
    }
    int size=PathUnitSize(a),other=PathUnitSize(b);
    if (size!=other) return size>other;
    if (auto* priority=FacingPriority(a,b)) return priority==&a;
    return a.GetId().value<b.GetId().value;
}

bool IgnoreFormationMate(const Unit& mover,const Unit& other) {
    return !mover.HasState(UNITSTATE_Attacking) && !other.HasState(UNITSTATE_Attacking) &&
        SameFormation(mover,other);
}

bool IgnorePathUnit(const Unit& mover,const Unit* other,int mode) {
    if (!other || other->IsDead() || other->IsDestroyed() || other==&mover ||
        !other->HasUnitMotion()) return true;
    if (mode==1 && draw::CompareVectorBytes(other->GetPosition(),other->mVariable.mTransform44.position))
        return true;
    if (other->HasState(UNITSTATE_Attached) || mover.mVariable.mLayer!=other->mVariable.mLayer)
        return true;
    if (Naval(mover) && !Naval(*other)) return true;
    if (other->mUnknown9AF && (other->mVariable.mLayer==LAYER_Air || other->mTransport)) return true;
    if ((mover.GetFootprint()->mFlags&1) && !other->GetFootprint()->mFlags) return true;
    bool waiting=mover.HasState(UNITSTATE_WaitingForTransport);
    bool otherWaiting=other->HasState(UNITSTATE_WaitingForTransport);
    if (waiting && otherWaiting && mover.mBuildTarget.Get()==other->mBuildTarget.Get()) return true;
    if (mover.HasState(UNITSTATE_Upgrading) && other->mRelatedUnit.Get()==&mover) return true;
    if (mode==2) return false;
    if (other->mUnknown9AF && mover.mArmy==other->mArmy) return true;
    if (!waiting && otherWaiting) return false;
    return UnitHasPathPriority(mover,*other);
}

bool IntersectPathBox(Entity& entity,const draw::Box3f& box,SpatialHit& hit) {
    auto* primitive=entity.mSpatial ? entity.mSpatial->collision.get():nullptr;
    if (!primitive || !primitive->IntersectBox(box,hit.value)) return false;
    hit.entity=&entity;
    return true;
}

bool PathUnitBlocked(const BuildOccupancy& world,SOCellPos cell,const Unit& mover,int mode) {
    const auto& fp=*mover.GetFootprint();
    // The broad query uses a square. Only large obstacles need an
    // intersection test with the mover's rectangular footprint.
    int side=fp.MaxDimension();
    gpg::AxisAlignedBox bounds{{float(cell.x),-1000.f,float(cell.z)},
                               {float(cell.x+side),1000.f,float(cell.z+side)}};
    gpg::fastvector_n<SpatialHit,10> hits;
    world.QueryUnitBounds(bounds,hits);
    for (auto& hit:hits) {
        auto* other=hit.entity ? hit.entity->AsUnit():nullptr;
        if (!other) continue;
        auto layer=other->mVariable.mLayer;
        if (layer==LAYER_Land) {
            if ((fp.mFlags&1) && !(other->GetFootprint()->mFlags&1)) continue;
        } else if (layer==LAYER_Air || layer==LAYER_Sub) continue;
        if (IgnoreFormationMate(mover,*other)) continue;
        if (IgnorePathUnit(mover,other,mode)) continue;
        if (!other->HasUnitMotion() || PathUnitSize(*other)<=1) return true;
        draw::Box3f box{{float(cell.x)+side*.5f,0,float(cell.z)+side*.5f},
                       {{1,0,0},{0,1,0},{0,0,1}},{fp.mSizeX*.5f,1000.f,fp.mSizeZ*.5f}};
        SpatialHit contact{};
        if (IntersectPathBox(*other,box,contact)) return true;
    }
    return false;
}

bool PathUnitBlocked(const BuildOccupancy& world,const Unit& mover,gpg::Vector3 from,
                     gpg::Vector3 to,int mode) {
    if (draw::EqualVectorBytes(from,to)) return false;
    float dx=to.x-from.x,dz=to.z-from.z;
    auto direction=draw::Unit({dx,0,dz});
    // 0x107e890 stores a quarter turn about Y for the lateral axis.
    static const auto turn=draw::RotationY(1.5707963705062866f);
    float width=mover.GetUnitBlueprint()->mSizeX*.5555555820465088f;
    float length=float(std::sqrt(double(dz*dz+dx*dx))*.5);
    draw::Box3f box{(from+to)*.5f,{turn.Rotate(direction),{0,1,0},direction},
                    {width,1000.f,length}};
    gpg::fastvector_n<SpatialHit,10> hits;
    world.QueryOrientedBox(box,0x100,hits);
    for (auto& hit:hits) {
        auto* other=hit.entity ? hit.entity->AsUnit():nullptr;
        if (!other || other->mVariable.mLayer==LAYER_Air || other->mVariable.mLayer==LAYER_Sub)
            continue;
        if (IgnoreFormationMate(mover,*other)) continue;
        if (!IgnorePathUnit(mover,other,mode)) return true;
    }
    return false;
}

bool PathUnitBlocked(const BuildOccupancy& world,const Unit& mover,SOCellPos from,
                     SOCellPos to,int mode) {
    if (from.x==to.x && from.z==to.z) return PathUnitBlocked(world,from,mover,mode);
    auto& fp=*mover.GetFootprint();
    auto center=[&](SOCellPos cell) {
        return gpg::Vector3{cell.x+fp.mSizeX*.5f,0,cell.z+fp.mSizeZ*.5f};
    };
    return PathUnitBlocked(world,mover,center(from),center(to),mode);
}

bool PathUnitBlocked(const Unit& mover,gpg::Vector3 location) {
    auto& fp=*mover.GetFootprint();
    auto cell=SOCellPos::FromCenter({location.x,location.z},fp.mSizeX,fp.mSizeZ);
    return PathUnitBlocked(*mover.mSim->mOccupancy,cell,mover,2);
}
} // namespace Moho