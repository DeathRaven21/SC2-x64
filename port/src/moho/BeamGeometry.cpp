#include "BeamGeometry.h"
#include "../gpg/FloatMath.h"
#include <limits>

namespace Moho {
namespace draw {

Rotation Nlerp(const Rotation& a,const Rotation& b,float t) {
    // The SIMD version returns the first input unchanged when every lane
    // differs by at most epsilon, even when it is not a unit quaternion.
    if (std::fabs(a.w-b.w)<=1.e-6f && std::fabs(a.x-b.x)<=1.e-6f &&
        std::fabs(a.y-b.y)<=1.e-6f && std::fabs(a.z-b.z)<=1.e-6f)
        return Rotation::Load(a);
    t=t>0 ? t : 0;
    t=t<1 ? t : 1;
    const float dot=(b.x*a.x+b.z*a.z)+(b.w*a.w+b.y*a.y);
    auto lane=[&](float x,float y) {
        if (dot<0) y=0.f-y;
        return (y-x)*t+x;
    };
    Rotation q{lane(a.w,b.w),lane(a.x,b.x),lane(a.y,b.y),lane(a.z,b.z)};
    const float n=(q.z*q.z+q.x*q.x)+(q.y*q.y+q.w*q.w);
    // CMPNEQPS masks infinite squared lengths. A zero length still divides.
    if (n==std::numeric_limits<float>::infinity()) return {};
    const float d=std::sqrt(n);
    return {q.w/d,q.x/d,q.y/d,q.z/d};
}

gpg::Vector3 TransformPoint(const Pose& pose,gpg::Vector3 point) {
    return pose.position+pose.rotation.Rotate(point);
}

} // namespace draw

void AppendBeam(const SWorldBeam& beam,float time,std::vector<BeamVertex>& vertices) {
    float t=beam.rate*time;
    if (t>1) t=1;
    auto sample=[t](const VTransform (&pair)[2]) -> VTransform {
        const auto& a=pair[0];
        const auto& b=pair[1];
        // Translation extrapolates at negative times. Rotation clamps to zero.
        return {draw::Nlerp(a.rotation,b.rotation,t),a.position+(b.position-a.position)*t};
    };
    const auto start=sample(beam.start);
    const auto end=beam.separateEnd ? sample(beam.end) : start;
    const auto from=draw::TransformPoint(start,beam.offset[0]);
    const auto to=draw::TransformPoint(end,beam.offset[1]);
    auto direction=from-to;
    float v=1;
    if (beam.textureRepeat!=0) {
        auto [x,y,z]=direction;
        v=float(draw::Sqrt(x*x+z*z+y*y)*beam.textureRepeat);
    }
    draw::Normalize(direction);
    const gpg::Vector3 reverse{-direction.x,-direction.y,-direction.z};

    auto append=[&](gpg::Vector3 point,gpg::Vector3 dir,int endpoint,float u,float tv) {
        // 0x4c3b20, 0x4cc260. Every component passes through FLD/FSTP.
        using gpg::LoadX87;
        vertices.push_back({point,dir,LoadX87(beam.width),draw::LoadVector(beam.color[endpoint]),u,tv,
                            {LoadX87(beam.textureParameters[0]),LoadX87(beam.textureParameters[1])}});
    };
    append(from,direction,0,1,0);
    append(to,direction,1,1,v);
    append(to,reverse,1,0,v);
    append(from,reverse,0,0,0);
}

} // namespace Moho
