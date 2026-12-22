#include "UICommandGraph.h"
#include "DrawMath.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using gpg::Vector3;

struct Direction {
    Vector3 sum{};
    int count=0;
};

float Squared(Vector3 v) { return (v.z*v.z+v.y*v.y)+v.x*v.x; }

// 0xa27360. Edge order determines the individual offsets at a branch.
// A lone edge gets the same first offset as a multi-edge branch.
Direction Accumulate(const gpg::fastvector<CommandEdge*>& edges,bool incoming,int limit) {
    Direction result;
    auto width=std::max(1.f,float(edges.size())-1);
    for (std::size_t i=0;i<edges.size();++i) {
        auto& edge=*edges[i];
        auto delta=edge.dest->Position()-edge.source->Position();
        int n=std::min(edge.count,limit);
        float d=Squared(delta);
        if (d>0.f) {
            auto scale=static_cast<long double>(n)/std::sqrt(static_cast<long double>(d));
            delta={float(delta.x*scale),float(delta.y*scale),float(delta.z*scale)};
        }
        result.sum=result.sum+delta;
        result.count+=n;
        (incoming?edge.input:edge.output)=float(i)/width-.5f;
    }
    return result;
}

void CalculateNode(CommandWaypoint& node,int limit) {
    auto incoming=Accumulate(node.incoming,true,limit);
    auto outgoing=Accumulate(node.outgoing,false,limit);
    auto sum=outgoing.sum+incoming.sum;
    double length=draw::Sqrt(Squared(sum));
    node.tangent=length>1e-6f ? sum*(1.f/float(length)):Vector3{};
    node.size=float(draw::Sqrt(float(std::max(incoming.count,outgoing.count))));
}
} // namespace

void UICommandGraph::Layout() {
    for (auto& [key,node]:mOrigins) CalculateNode(node,mParams.maxNodeUnits);
    for (auto& [key,node]:mWaypoints) CalculateNode(node,mParams.maxNodeUnits);
}

unsigned CommandEdge::TravelTicks(const UserEntityMap& entities) const {
    auto* cmd=dest->command.Get();
    if (!cmd) return 0;
    switch (cmd->Type()) {
    case UNITCOMMAND_Move:
    case UNITCOMMAND_FormMove:
    case UNITCOMMAND_BuildMobile:
    case UNITCOMMAND_Attack:
    case UNITCOMMAND_FormAttack:
    case UNITCOMMAND_Patrol:
    case UNITCOMMAND_FormPatrol:
    case UNITCOMMAND_AggressiveMove:
    case UNITCOMMAND_FormAggressiveMove:
        break;
    default: return 0;
    }
    float speed=std::numeric_limits<float>::max();
    for (auto& [key,member]:cmd->Members(entities)) {
        auto* entity=member.Get();
        auto* bp=entity && entity->mBlueprint ? entity->mBlueprint->AsUnit():nullptr;
        if (!bp) continue;
        float v=bp->mAir.mCanFly?bp->mAir.mMaxAirspeed:bp->mPhysics.mMaxSpeed;
        if (v>0.f && v<speed) speed=v;
    }
    if (speed==std::numeric_limits<float>::max()) return 0;
    auto d=source->Position()-dest->Position();
    float distance=float(draw::Sqrt((d.x*d.x+d.y*d.y)+d.z*d.z));
    float ticks=std::ceil((distance*10.f)/speed);
    return ticks>=2147483648.f ? 0x80000000u:unsigned(ticks);
}
} // namespace Moho
