#include "BoxContact.h"
#include "SimPrecision.h"
#include "../gpg/FloatMath.h"

namespace Moho::draw {
using gpg::Vector3;
namespace {
float DotYZX(Vector3 p,Vector3 q) { return p.y*q.y+p.z*q.z+p.x*q.x; }
float DotZYX(Vector3 p,Vector3 q) { return p.z*q.z+p.y*q.y+p.x*q.x; }
Vector3 Negate(Vector3 p) { return {-p.x,-p.y,-p.z}; }
} // namespace

Projection Project(const Box3f& box,Vector3 d) {
    // The center is an SSE projection. The radius stays on the x87
    // stack until all three weighted absolute dot products are added.
    auto projectRadius=[&](auto precision) {
        using Real=decltype(precision);
        auto radiusOn=[&](int i) {
            auto a=box.axis[i];
            return std::fabs(Real(a.y)*d.y+Real(a.z)*d.z+Real(a.x)*d.x)*box.extent[i];
        };
        return float(radiusOn(2)+radiusOn(1)+radiusOn(0));
    };
    const float center=DotYZX(box.center,d);
    const float radius=SimPrecision::Single() ? projectRadius(0.f) : projectRadius(0.);
    return {center-radius,center+radius};
}

bool Separated(const Box3f& a,const Box3f& b,Vector3 d,float& overlap) {
    const auto x=Project(a,d),y=Project(b,d);
    if (x.low>y.high || y.low>x.high) return true;
    const float hi=y.high>x.high ? x.high : y.high;
    const float lo=x.low>y.low ? x.low : y.low;
    overlap=hi-lo;
    return false;
}

Vector3 SupportOpposite(const Box3f& box,Vector3 d) {
    auto p=box.center;
    for (int i=0;i<3;++i) p[i]=gpg::LoadX87(p[i]);
    for (int i=0;i<3;++i) {
        auto v=box.axis[i];
        const float t=DotYZX(v,d);
        if (t<-.001f) p=p+v*box.extent[i];
        // The first axis alone includes the positive threshold.
        else if (i==0 ? t>=.001f : t>.001f) p=p-v*box.extent[i];
    }
    return p;
}

bool Contact(const Box3f& a,const Box3f& b,BoxContact& result) {
    result.normal={};
    result.depth=0;
    // The order determines which axis wins if overlaps tie.
    constexpr int order[]={0,2,1};
    Vector3 axes[15];
    for (int i=0;i<3;++i) {
        axes[i]=a.axis[order[i]];
        axes[3+i]=b.axis[order[i]];
        for (int j=0;j<3;++j) axes[6+3*i+j]=Cross(axes[i],b.axis[order[j]]);
    }
    float overlaps[15];
    for (int i=0;i<15;++i)
        if (Separated(a,b,axes[i],overlaps[i])) return false;

    int winner=-1;
    float depth=1.e9f;
    for (int i=0;i<15;++i) {
        const auto d=axes[i];
        const float squared=d.Dot(d);
        if (squared<1.e-6f) continue;
        const double scale=SimPrecision::Single() ? 1.f/std::sqrt(squared) : 1./Sqrt(squared);
        const float overlap=overlaps[i]*float(scale);
        if (overlap<depth) {
            winner=i;
            depth=overlap;
            axes[i]={float(d.x*scale),float(d.y*scale),float(d.z*scale)};
        }
    }
    if (winner<0) return false;
    auto n=axes[winner];
    auto delta=b.center-a.center;
    if (delta.z*n.z+n.x*delta.x+delta.y*n.y>0.f) n*=-1.f;

    if (winner<6) {
        result.normal=n;
        result.depth=depth;
        // Both face cases use the first box as their support source.
        if (winner<3) {
            result.second=SupportOpposite(a,Negate(n));
            result.first=result.second-n*depth;
        } else {
            result.first=SupportOpposite(a,n);
            result.second=result.first+n*depth;
        }
        return true;
    }

    // Edge contacts retain the zeroed normal and depth. The first
    // support point is already stored on the near-parallel failure path.
    const auto u=a.axis[order[(winner-6)/3]];
    const auto v=b.axis[order[(winner-6)%3]];
    result.first=SupportOpposite(a,n);
    const auto q=SupportOpposite(b,Negate(n));
    const auto w=Cross(n,v);
    const float determinant=DotZYX(u,w);
    if (std::fabs(determinant)<1.e-6f) return false;
    const auto p=result.first;
    const float t=(DotZYX(q,w)-(w.x*p.x+w.z*p.z+p.y*w.y))/determinant;
    result.first=p+u*t;
    result.second=result.first+n*depth;
    return true;
}

} // namespace Moho::draw
