#include "SimResources.h"
#include "DebugDraw.h"
#include "DrawCull.h"
#include "GridLine.h"
#include "gpg/RectOps.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
using namespace gpg;
Rect2i Footprint(const Vector3& p,const Vector2i& size) {
    // The FISTP results pass through signed 16-bit registers before the
    // full-width extents are added. Only X and Z are used.
    int x=std::int16_t(RoundToInt(p.x-0.5f*size.x));
    int z=std::int16_t(RoundToInt(p.z-0.5f*size.y));
    return {x,z,int(unsigned(x)+size.x),int(unsigned(z)+size.y)};
}
bool Encloses(const Rect2i& a,const Rect2i& b) {
    return a.x0<=b.x0 && a.x1>=b.x1 && a.y0<=b.y0 && a.y1>=b.y1;
}
bool Visible(const draw::Frustum& f,const draw::HeightField& h,const Rect2i& a) { // 0x5e8b60
    auto bounds=draw::EmptyBox();
    for (int x:{a.x0,a.x1}) for (int z:{a.y0,a.y1}) {
        // Clamp the sample address only. Off-map corners keep their world coordinates.
        const auto i=std::size_t(std::clamp(z,0,h.height-1))*h.width+std::clamp(x,0,h.width-1);
        Vector3 p{float(x),h.data[i]*(1.f/128),float(z)};
        bounds.Merge({p,p});
    }
    return draw::Visible(f,bounds);
}
} // namespace

void CSimResources::Add(EResourceType t,const Rect2i& r) {
    mDeposits.push_back({r,t});
}
void CSimResources::Add(EResourceType t,const Vector3& p,const Vector2i& size) {
    Add(t,Footprint(p,size));
}
bool CSimResources::Overlaps(const Rect2i& r,EResourceType t) const {
    for (auto& d:mDeposits) {
        auto& a=d.area;
        if (t==d.type && r.x0<a.x1 && a.x0<r.x1 && r.y0<a.y1 && a.y0<r.y1 &&
            r.x0<r.x1 && r.y0<r.y1 && a.x0<a.x1 && a.y0<a.y1) return true;
    }
    return false;
}
bool CSimResources::Overlaps(const Vector3& p,const Vector2i& size,EResourceType t) const {
    return Overlaps(Footprint(p,size),t);
}
void CSimResources::AppendVisible(const draw::Frustum& f,const draw::HeightField& h,
                                   fastvector<ResourceDeposit>& out,EResourceType filter) const {
    if (!h.data || h.width<=0 || h.height<=0) return;
    const auto count=mDeposits.size();
    for (std::size_t i=0;i<count;++i) {
        auto& d=mDeposits[i];
        if ((filter==RESTYPE_None || filter==d.type) && Visible(f,h,d.area)) out.InsertRange(out.end(),&d,&d+1);
    }
}
bool CSimResources::Fits(EResourceType t,const Rect2i& r) const {
    for (auto& d:mDeposits)
        if (t==d.type && (Encloses(r,d.area) || Encloses(d.area,r))) return true;
    return false;
}
bool CSimResources::Fits(EResourceType t,const Vector3& p,const Vector2i& size) const {
    return Fits(t,Footprint(p,size));
}
bool CSimResources::Nearest(const Vector2i& source,Vector2i& destination,float radius,
                            EResourceType t) const {
    constexpr float none=std::numeric_limits<float>::max();
    float best=none;
    Vector2i result{};
    for (auto& d:mDeposits) {
        if (d.type!=t) continue;
        auto& a=d.area;
        Vector2i center{int(unsigned(a.x0)+Width(a)/2),int(unsigned(a.y0)+Height(a)/2)};
        // x87 compares the square root against the previous single-precision
        // distance before rounding the candidate to single for the radius test.
        double distance=source.DistanceTo(center);
        if (distance<best && float(distance)<=radius) {
            result=center;
            best=float(distance);
        }
    }
    if (best==none) return false;
    destination=result;
    return true;
}
bool CSimResources::Overlaps(EResourceType t,const Rect2f& r) const {
    for (auto& d:mDeposits) {
        auto& a=d.area;
        if (t==d.type && gpg::Overlaps(r,{float(a.x0),float(a.y0),float(a.x1),float(a.y1)}))
            return true;
    }
    return false;
}
} // namespace Moho
