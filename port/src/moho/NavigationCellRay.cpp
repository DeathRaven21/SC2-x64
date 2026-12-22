#include "NavigationCellRay.h"
#include "NavigationRouteCost.h"
#include "AimMath.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include <cmath>

namespace Moho {
SCoordsVec2 CellDirection(SOCellPos from,SOCellPos to) {
    float d=EstimateCellDistance(from,to);
    if (!d) return {0.f,1.f};
    float scale=1.f/d;
    return {float(to.x-from.x)*scale,float(to.z-from.z)*scale};
}
std::uint8_t CellDirectionIndex(SOCellPos from,SOCellPos to) {
    if (from.x==to.x && from.z==to.z) return 0;
    return PathDirectionIndex(CellDirection(from,to));
}

std::uint8_t TurnPathDirection(std::uint8_t from,std::uint8_t to) {
    if (std::abs(int(from)-int(to))<=1) return to;
    auto angle=[](unsigned i) {
        auto d=PathDirection(i);
        return float(draw::Atan2(d.x,d.z));
    };
    float a=angle(from);
    float next=draw::WrapAngle(a+draw::WrapAngle(angle(to)-a));
    return PathDirectionIndex({float(draw::Sine(next)),float(draw::Cosine(next))});
}

void NavigationCellRay::Initialize(SCoordsVec2 from,SCoordsVec2 to,float width) {
    flags&=~1u;
    float inverse=1.f/width;
    auto cell=[&](float v)->std::int16_t {
        // FRNDINT followed by FISTP and a decrement on an unordered
        // comparison. Only the low word survives the store.
        float p=inverse*v;
        if (std::isnan(p)) return -1;
        if (!(p>=-0x1p31f && p<0x1p31f)) return 0;
        return std::int16_t(int(std::floor(p)));
    };
    start={cell(from.x),cell(from.z)};
    end={cell(to.x),cell(to.z)};
    auto axis=[&](float a,float b,std::int16_t i,std::int16_t& direction,float& t,float& dt) {
        direction=b>a?1:a>b?-1:0;
        float span=std::abs(b-a);
        if (!(span>0.f)) { t=0.f;dt=1.f;return; }
        float edge=float(i)*width;
        // The positive direction subtracts the endpoint from the far
        // edge. The opposite direction measures from the starting point.
        float distance=a<b?(edge+width)-b:a-edge;
        float inv=1.f/span;
        t=inv*distance;
        dt=inv*width;
    };
    axis(from.x,to.x,start.x,step.x,first.x,delta.x);
    axis(from.z,to.z,start.z,step.z,first.z,delta.z);
}
} // namespace Moho
