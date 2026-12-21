#include "RaisedPlatformIndex.h"
#include "BuildOccupancy.h"
#include "DrawMath.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "../gpg/FloatMath.h"
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
struct PlatformEntry final : NavigationAgent {
    explicit PlatformEntry(Unit& u) : owner(u) {                              // 0x798f10
        mIndexMask=1u<<(u.ArmyIndex()&31);
        mPosition=u.GetPosition();
    }
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override {
        throw std::logic_error("stationary platform cannot join a navigation group");
    }
    Unit& owner;
};

void Visit(void* ctx,NavigationAgent& entry) {                                 // 0x83c3e0
    auto& unit=*static_cast<Unit*>(ctx);
    auto& platform=static_cast<PlatformEntry&>(entry).owner;
    const auto& bounds=platform.mRaisedPlatformData->bounds;
    const auto& agent=*unit.mNavigationAgent;
    const auto p=agent.mPosition;
    float r=agent.mRadius;
    if (p.x+r>=bounds.low.x && bounds.high.x>=p.x-r &&
        p.z+r>=bounds.low.z && bounds.high.z>=p.z-r)
        unit.mUnitMotion->mRaisedPlatform.Set(&platform);
}
} // namespace

bool RaisedPlatformIndex::RefreshBounds(Unit& unit) {
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) return false;
    const auto& vertices=bp->mPhysics.mRaisedPlatforms;
    if (vertices.empty() || vertices.size()%3!=0) return false;
    auto& data=unit.mRaisedPlatformData;
    if (!data) data=std::make_unique<RaisedPlatformData>();
    const auto p=unit.GetPosition();
    constexpr float f=std::numeric_limits<float>::max();
    auto& b=data->bounds;
    b={{f,f,f},{-f,-f,-f}};
    auto expand=[](float& low,float& high,float x) {
        low=x>low ? low:x;
        high=x>high ? x:high;
    };
    // Stored triples are X, Z, height. Bounds use world coordinates.
    for (std::size_t i=0;i<vertices.size();i+=3) {
        expand(b.low.x,b.high.x,vertices[i]+p.x);
        expand(b.low.z,b.high.z,vertices[i+1]+p.z);
        expand(b.low.y,b.high.y,vertices[i+2]+p.y);
    }
    return true;
}

bool RaisedPlatformIndex::Attach(Unit& unit) {
    if (!unit.mArmy || !RefreshBounds(unit)) return false;
    auto& data=*unit.mRaisedPlatformData;
    auto agent=std::make_unique<PlatformEntry>(unit);
    float x=data.bounds.low.x-data.bounds.high.x;
    float z=data.bounds.low.z-data.bounds.high.z;
    agent->mRadius=float(draw::Sqrt(z*z+x*x));
    mIndex.Attach(*agent);
    data.entry=std::move(agent);
    return true;
}

bool RaisedPlatformIndex::Detach(Unit& unit) {
    auto* data=unit.mRaisedPlatformData.get();
    if (!data || !data->entry || data->entry->mIndex!=&mIndex) return false;
    data->entry.reset();                                                     // 0x798fb0
    return true;
}

void RaisedPlatformIndex::Refresh(Unit& unit) {
    auto* motion=unit.mUnitMotion;
    if (!motion) return;
    motion->mRaisedPlatform.Set(nullptr);
    const auto* a=unit.mNavigationAgent;
    if (!a) return;
    auto* data=unit.mRaisedPlatformData.get();
    mIndex.Query(data ? data->entry.get() : nullptr,
        {gpg::LoadX87(a->mPosition.x),gpg::LoadX87(a->mPosition.z)},
        gpg::LoadX87(a->mRadius),a->mIndexMask,Visit,&unit);
}
void RefreshUnitPlatform(Unit& unit) {
    auto* space=unit.mSim ? unit.mSim->mOccupancy : nullptr;
    if (space && space->platforms) space->platforms->Refresh(unit);
    else if (unit.mUnitMotion) unit.mUnitMotion->mRaisedPlatform.Set(nullptr);
}
} // namespace Moho
