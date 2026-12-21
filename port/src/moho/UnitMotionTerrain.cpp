#include "UnitMotion.h"
#include "CommandGroups.h"
#include "CommandPath.h"
#include "LuaVectorMath.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "Orientation.h"
#include "RaisedPlatform.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

float GroundSample(const STIMap& map,Vec p,const Unit* platform,bool surface) {
    // 0x701880 includes water for hover and jump. Other chassis run the
    // height-field query directly, including the platform offset if present.
    float y=surface ? map.SurfaceHeight(p.x,p.z):float(map.TerrainHeight(p.x,p.z));
    return platform ? RaisedPlatformHeight(platform,p)+y : y;
}

void AlignHover(draw::Rotation& q,Vec up) {
    draw::Normalize(up);
    auto d=draw::AlignDirections(draw::RotateY(q),up);
    // The Z sum differs from the similar inlined product in AlignUp.
    q={q.w*d.w-q.x*d.x-q.y*d.y-q.z*d.z,
       q.z*d.y+q.w*d.x+q.x*d.w-q.y*d.z,
       q.w*d.y+q.x*d.z+q.y*d.w-q.z*d.x,
       q.w*d.z+q.y*d.x+q.z*d.w-q.x*d.y};
}
} // namespace

void CUnitMotion::ConformToTerrain(VTransform& pose) {
    auto movement=mUnit->mUnitVariable.mMovement;
    bool hover=movement==RULEUMT_Hover || movement==RULEUMT_Jump;
    if (mUnknown90) {
        const auto& map=*mUnit->mSim->mMap;
        const auto& bp=*mUnit->GetUnitBlueprint();
        const auto* platform=mRaisedPlatform.Get();
        auto& p=pose.position;
        float x=bp.mSizeX*.5f,z=bp.mSizeZ*.5f;
        Vec corners[]{{x,0,z},{-x,0,z},{-x,0,-z},{x,0,-z}};
        float center=GroundSample(map,p,platform,hover);
        for (auto& v:corners) {
            v=pose.rotation.Rotate(v)+p;
            v.y=GroundSample(map,v,platform,hover);
            if (!platform && v.y-center < -bp.mSizeX) v.y=center;
        }
        auto normal=[&] {
            mGroundNormal=draw::Cross(corners[3]-corners[1],corners[2]-corners[0]);
            draw::Normalize(mGroundNormal);
            if (mGroundNormal.y>.5f) return true;
            mGroundNormal={0,1,0};
            return false;
        };
        // The first steep-slope rejection keeps the previous height and
        // dirty flag. The second, after cost masking, still updates height.
        if (!normal()) return;
        if (bp.mPhysics.mStandUpright) mGroundNormal={0,1,0};
        // The original compares the normalized Y to 9.0 (0x13b67d0).
        else if (!platform && mUnit->mNavigationAgent && mGroundNormal.y<9.f) {
            if (mUnit->mNavigationAgent->mFlagsA8&1) return;
            auto* paths=mUnit->mSim->mPathGrids;
            auto* grid=paths && !paths->costs.empty() ? paths->costs[0] : nullptr;
            if (grid) {
                bool recalc=false;
                // 0xb54980 clamps before accounting for grid origin.
                auto local=*grid;
                local.origin={};
                for (auto& v:corners) {
                    auto cell=ClampPathCell(local,TruncatedCell(v));
                    if (grid->At(cell)>=254) {
                        v.y=center;
                        recalc=true;
                    }
                }
                if (recalc) normal();
            }
        }
        float a=corners[0].y,b=corners[1].y,c=corners[2].y,d=corners[3].y;
        mGroundHeight=(d+c+b+a+center)*.2f;
        if (platform && mGroundNormal.y==1.f && mGroundHeight==map.SurfaceHeight(p.x,p.z))
            mRaisedPlatform.Set(nullptr);
        if (bp.mPhysics.mStandUpright || bp.mPhysics.mSinkLower) {
            float terrain=float(map.TerrainHeight(p.x,p.z));
            auto low=std::min({d,c,b,a,terrain});
            auto high=std::max({d,c,b,a,terrain});
            mGroundHeight-=(high-low)*.25f;
        }
        if (!hover) p.y=mGroundHeight;
    }
    if (hover) {
        pose.position.y=mUnit->GetAttributes().mValues[1]+mGroundHeight;
        AlignHover(pose.rotation,mGroundNormal+mRoll+mNormalOffsetD8);
    }
    mUnknown90=false;
}
} // namespace Moho
