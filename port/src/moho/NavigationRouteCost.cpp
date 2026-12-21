#include "NavigationRouteCost.h"
#include "DrawMath.h"
#include <cstring>
#include <limits>

namespace Moho {
namespace {
float Squared(SOCellPos a,SOCellPos b) {
    float x=float(a.x-b.x),z=float(a.z-b.z);
    return x*x+z*z;
}
} // namespace

// 0xb4b65e. The original ranks starts by an exponent-halving square
// root estimate. Only the nearest start gets an x87 square root.
float EstimateCellDistance(SOCellPos a,SOCellPos b) {
    if (a.x==b.x && a.z==b.z) return 0;
    float squared=Squared(a,b);
    std::uint32_t bits;
    std::memcpy(&bits,&squared,sizeof(bits));
    bits=(bits>>1)+0x1fc00000u;
    std::memcpy(&squared,&bits,sizeof(bits));
    return squared;
}

std::uint16_t RouteCostAt(const NavigationRoute& route,std::uint32_t id,SOCellPos p) {
    auto& starts=route.State().mStarts;
    auto found=starts.find(id);
    if (found!=starts.end() && found->second.mCost<0x8000) return found->second.mCost;
    const NavigationRouteStart* nearest=nullptr;
    float best=std::numeric_limits<float>::max();
    for (auto& entry:starts) {
        auto& start=entry.second;
        if (start.mCost>=0x8000) continue;
        auto distance=EstimateCellDistance(p,start.mCell);
        if (distance<best) {
            best=distance;
            nearest=&start;
        }
    }
    if (!nearest || (nearest->mCell.x==-1 && nearest->mCell.z==-1)) return 255;
    auto distance=draw::Sqrt(Squared(p,nearest->mCell));
    return std::uint16_t(unsigned(float(distance+nearest->mCost)));
}
} // namespace Moho
