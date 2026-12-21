#include "UnitMotion.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "Camera.h"
#include "CommandTaskActions.h"
#include "DrawBox.h"
#include "EntityScript.h"
#include "Frustum.h"
#include "HeightMap.h"
#include "LuaVectorMath.h"
#include "NavigationAgent.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitTerrain.h"
#include <stdexcept>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

bool LandingSpace(const Unit& u,Vec p) {
    auto* fp=u.GetFootprint();
    auto* space=u.mSim->mOccupancy;
    if (!space || !fp) throw std::logic_error("seabed landing requires occupancy and footprint");
    auto cell=SOCellPos::FromCenter({p.x,p.z},fp->mSizeX,fp->mSizeZ);
    auto layers=space->map.FootprintLayers(cell,*fp);
    if (u.mVariable.mLayer==LAYER_Water) layers&=~LAYER_Sub;
    return space->Layers(cell,*fp,layers)!=0;
}

bool SafeLanding(const Unit& u) {
    const auto& area=u.mSim->mMap->PlayableArea();
    auto p=u.GetPosition();
    if (area.x0>p.x || area.y0>p.z || p.x>area.x1 || p.z>area.y1) return false;
    // The original tests the unit's current pose, before applying the impact.
    auto up=draw::RotateY(u.GetTransform().rotation);
    return !(.667f>(up.z+up.x)*0.f+up.y);
}

void LevelPose(const Unit& u,VTransform& pose) {
    const auto& q=u.GetTransform().rotation;
    Vec up{0,1,0};
    if (!draw::CompareVectorBytes(q.Rotate(up),up)) return;
    auto x=q.Rotate({1,0,0}),z=q.Rotate({0,0,1});
    x.y=z.y=0;
    draw::Normalize(x);
    draw::Normalize(z);
    pose.rotation=draw::RotationFromMatrix({{{x.x,0,z.x},{x.y,1,z.y},{x.z,0,z.z}}});
}

void Impact(CUnitMotion& motion,VTransform& pose,SPhysBody& body,bool air) {
    auto& unit=*motion.mUnit;
    if (!unit.IsDead() && ((!air && !LandingSpace(unit,pose.position)) || !SafeLanding(unit)))
        RequireCommandActions(unit.mSim).Kill(unit,nullptr,"",0);
    const char* surface=air ? (unit.mVariable.mLayer==LAYER_Land ? "Terrain":"Water"):"Seabed";
    CallEntityMethod(unit,"OnImpact",surface);
    if (!unit.IsDead()) {
        motion.mVelocity=motion.mPreviousVelocity={};
        body.mVelocity=body.mAngularMomentum={};
        LevelPose(unit,pose);
        motion.SetMotionState(MotionState::None);
        if (auto* agent=unit.mNavigationAgent) agent->SetPosition(pose.position,false);
    } else if (air && unit.mVariable.mLayer==LAYER_Water) {
        body.mVelocity*=.02f;
        motion.mVelocity=body.mVelocity;
        motion.mAngularMomentum*=.2f;
    } else motion.SetMotionState(MotionState::Crashed);
}

void ChangeAirLayer(Unit& unit,bool hit,float y,float ground,float water) {
    bool amphibious=unit.mUnitVariable.mMovement==RULEUMT_Amphibious;
    if (hit) {
        ChangeUnitLayer(unit,water<y ? LAYER_Land:amphibious ? LAYER_Seabed:LAYER_Water);
    } else if (!amphibious && y<=water) {
        ChangeUnitLayer(unit,LAYER_Water);
    } else if (y<=ground) {
        ChangeUnitLayer(unit,amphibious && ground<water ? LAYER_Seabed:LAYER_Land);
    }
}
} // namespace

float CUnitMotion::AdvanceBallistic(VTransform& pose,bool air) {
    auto& u=*mUnit;
    auto& body=u.RequireBody();
    auto& physics=*u.mSim->mPhysConstants;
    auto& map=*u.mSim->mMap;
    bool jump=u.mUnitVariable.mMovement==RULEUMT_Jump;
    if (!air || jump) body.SetTransform(pose);
    auto v=u.GetVelocity();
    if (!air) mVelocity=v+v*(-.1f)*.3f;
    auto gravity=mGravityOverride==std::numeric_limits<float>::max()
        ? physics.mGravity:Vec{0,mGravityOverride,0};
    auto origin=pose.position;
    auto destination=origin+(v+gravity*(.1f*.1f)+mBallisticImpulse*.1f);
    mBallisticImpulse={};
    auto segment=draw::Segment3f::Between(origin,destination);
    // Even after a tumble changes the segment, the time fraction uses
    // the original straight-line length.
    float distance=segment.extent*2;
    if (draw::CompareVectorBytes(mAngularMomentum,{})) {
        if (air) {
            body.AdvanceTumble(.1f,mAngularMomentum);
            body.AdvanceFall(.1f,physics.mAirDensity);
        } else body.AdvanceBallistic(.1f,mAngularMomentum,physics.mWaterDensity);
        pose=body.GetTransform();
        if (!air || jump) pose.position=pose.position+mVelocity;
        segment=draw::Segment3f::Between(origin,pose.position);
    }
    draw::Ray ray{segment.center-segment.direction*segment.extent,
                  segment.direction,0,segment.extent*2};
    draw::Point2 times{};
    auto contact=map.Heights().Intersect(ray,&times);
    float ground=float(map.TerrainHeight(origin.x,origin.z));
    auto previous=u.mVariable.mLayer;
    float interval=1.f;
    bool hit=HasCoordinates(contact);
    if (hit) {
        destination=contact;
        interval=times.x/distance;
    }
    if (air) ChangeAirLayer(u,hit,destination.y,ground,map.WaterElevation());
    else if (destination.y-ground<=.25f) ChangeUnitLayer(u,LAYER_Seabed);
    if (!draw::CompareVectorBytes(mAngularMomentum,{}) || hit) pose.position=destination;
    if (u.mVariable.mLayer!=previous) Impact(*this,pose,body,air);
    return interval<.001f ? .001f:interval;
}
} // namespace Moho
