#include "DrawBounds.h"
#include "SimPrecision.h"
#include <cmath>
#include <limits>

namespace Moho::draw {

bool Overlaps(const gpg::AxisAlignedBox& box,const gpg::Sphere& s) {
    auto offset=[](float x,float low,float high) {
        const float a=low-x,b=x-high;
        const float d=a>b ? a : b;
        return 0.f>d ? 0.f : d;
    };
    const float x=offset(s.center.x,box.low.x,box.high.x);
    const float y=offset(s.center.y,box.low.y,box.high.y);
    const float z=offset(s.center.z,box.low.z,box.high.z);
    // Tangent spheres count here. The distance is accumulated Z first.
    return s.radius*s.radius>=z*z+y*y+x*x;
}

double Power(float base,float exponent) { return std::pow(double(base),double(exponent)); }
double LengthSquared(gpg::Vector3 v) {
    if (SimPrecision::Single()) return v.x*v.x+v.y*v.y+v.z*v.z;
    return double(v.x)*v.x+double(v.y)*v.y+double(v.z)*v.z;
}
gpg::Vector4 Broadcast(float x) { return {x,x,x,x}; }

std::array<uint32_t,4> PositiveMask(int x,int y,int z) {
    return {x>0 ? ~0u : 0u,y>0 ? ~0u : 0u,z>0 ? ~0u : 0u,0u};
}

const gpg::AxisAlignedBox& EmptyBox() {
    constexpr float inf=std::numeric_limits<float>::infinity();
    static constexpr gpg::AxisAlignedBox empty{{inf,inf,inf},{-inf,-inf,-inf}};
    return empty;
}

gpg::Matrix3 RotationAxes(const Rotation& q) {
    return Pose{q,{}}.ToMatrix().Upper3();
}

Box3f TransformBox(const gpg::AxisAlignedBox& box,const Pose& pose) {
    const auto axes=RotationAxes(pose.rotation);
    auto center=(box.low+box.high)*.5f;
    gpg::Vector3 world;
    for (int i=0;i<3;++i)
        world[i]=pose.position[i]+(axes.row[2][i]*center.z+axes.row[1][i]*center.y+
                                   axes.row[0][i]*center.x);
    return {world,{axes.row[0],axes.row[1],axes.row[2]},(box.high-box.low)*.5f};
}

const gpg::Sphere& InvalidSphere() {
    constexpr float nan=std::numeric_limits<float>::quiet_NaN();
    static constexpr gpg::Sphere invalid{{nan,nan,nan},nan};
    return invalid;
}

Frustum BoxFrustum(const Box3f& box) {
    Frustum frustum;
    frustum.planes.resize(6,{});
    for (int i=0;i<3;++i) {
        const auto& n=box.axis[i];
        const auto& c=box.center;
        const float d=n.y*c.y+n.z*c.z+n.x*c.x;
        frustum.planes[2*i]={n,box.extent[i]+d};
        frustum.planes[2*i+1]={{-n.x,-n.y,-n.z},box.extent[i]-d};
    }
    frustum.Rebuild();
    return frustum;
}

} // namespace Moho::draw
