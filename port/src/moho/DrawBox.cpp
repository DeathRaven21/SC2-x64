#include "DrawBox.h"
#include "DrawMath.h"
#include "BoundsReflect.h"
#include "../gpg/FloatMath.h"
#include <limits>

namespace Moho::draw {
using gpg::AxisAlignedBox;
using gpg::Vector3;
namespace {
Vector3 Load(Vector3 v) {
    return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
}

void Include(AxisAlignedBox& limits,const Box3f& box) {
    // MINPS/MAXPS select the second operand on ties or unordered input.
    for (auto point:Corners(box))
        for (int i=0;i<3;++i) {
            if (!(limits.low[i]<point[i])) limits.low[i]=point[i];
            if (!(limits.high[i]>point[i])) limits.high[i]=point[i];
        }
}
} // namespace

AxisAlignedBox LoadBounds(Vector3 low,Vector3 high) {
    return {Load(low),Load(high)};
}

gpg::Sphere LoadSphere(Vector3 center,float radius) { return {Load(center),radius}; }

Box3f LoadBox(const Box3f& b) {
    return {Load(b.center),{Load(b.axis[0]),Load(b.axis[1]),Load(b.axis[2])},b.extent};
}

Segment3f LoadSegment(Vector3 center,Vector3 direction,float extent) {
    return {Load(center),Load(direction),extent};
}

Segment3f Segment3f::Between(Vector3 a,Vector3 b) {
    const Vector3 d=(b-a)*0.5f;
    const float length=float(Sqrt(d.y*d.y+d.z*d.z+d.x*d.x));
    return {a+d,length>0.f ? d*(1.f/length) : Vector3{},length};
}

const Box3f& InvalidBox() {
    const auto& invalid=InvalidVector3f();
    static const Box3f box{invalid,{invalid,invalid,invalid},invalid};
    return box;
}

std::array<Vector3,8> Corners(const Box3f& box) {
    // Preserve the original SSE destination when both operands carry
    // NaNs. Clang can otherwise exchange the two sides of a + or *.
    auto mul=[](float x,float y) { return std::isnan(x) ? gpg::LoadX87(x) : x*y; };
    auto add=[](float x,float y) { return std::isnan(x) ? gpg::LoadX87(x) : x+y; };
    std::array<Vector3,8> corners;
    for (int i=0;i<3;++i) {
        float a=mul(box.axis[0][i],box.extent.x);
        float b=i==0 ? mul(box.extent.y,box.axis[1][i]) : mul(box.axis[1][i],box.extent.y);
        float c=mul(box.axis[2][i],box.extent.z);
        float left=box.center[i]-a;
        float right=i==1 ? add(box.center[i],a) : add(a,box.center[i]);
        float face[]={left-b,right-b,add(right,b),add(left,b)};
        for (int k=0;k<4;++k) {
            corners[k][i]=face[k]-c;
            corners[k+4][i]=add(face[k],c);
        }
    }
    return corners;
}

AxisAlignedBox Enclose(const Box3f& box) {
    constexpr float m=std::numeric_limits<float>::max();
    AxisAlignedBox result{{m,m,m},{-m,-m,-m}};
    Include(result,box);
    return result;
}

AxisAlignedBox Enclose(const Box3f& a,const Box3f& b) {
    auto result=Enclose(a);
    Include(result,b);
    return result;
}

} // namespace Moho::draw
