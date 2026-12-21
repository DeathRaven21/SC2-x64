#include "Frustum.h"
#include "../gpg/FloatMath.h"
#include <cstdint>
#include <cstring>

namespace Moho::draw {
using gpg::LoadX87;

Pose Pose::Load(const Rotation& q,gpg::Vector3 p) {
    return {Rotation::Load(q),{LoadX87(p.x),LoadX87(p.y),LoadX87(p.z)}};
}

Pose Pose::Inverse() const {
    Rotation q{rotation.w,-rotation.x,-rotation.y,-rotation.z};
    return {q,q.Rotate({-position.x,-position.y,-position.z})};
}

gpg::Matrix4 Pose::ToMatrix() const {
    const auto [w,x,y,z]=rotation;
    const float w2=w*2.f,x2=x*2.f,y2=y*2.f,z2=z*2.f;
    const float xx=x2*x,yy=y2*y,zz=z2*z;
    const float xy=y2*x,xz=z2*x,yz=z2*y;
    const float wx=w2*x,wy=w2*y,wz=w2*z;
    return {{{1.f-(zz+yy),wz+xy,xz-wy,0},
             {xy-wz,1.f-(zz+xx),yz+wx,0},
             {wy+xz,yz-wx,1.f-(yy+xx),0},
             {LoadX87(position.x),LoadX87(position.y),LoadX87(position.z),1}}};
}

Ray Ray::Between(gpg::Vector3 a,gpg::Vector3 b) {
    auto delta=b-a;
    float distance=float(Normalize(delta));
    return {{a.x,LoadX87(a.y),LoadX87(a.z)},delta,0,distance};
}

gpg::Vector4 LoadVector(const gpg::Vector4& v) {
    return {LoadX87(v.x),LoadX87(v.y),LoadX87(v.z),LoadX87(v.w)};
}

gpg::Plane NormalizePlane(gpg::Vector4 v) {
    const double scale=1./Sqrt(v.x*v.x+v.y*v.y+v.z*v.z);
    // The normal uses a stored float. Distance consumes the x87 reciprocal.
    const volatile double product=scale*v.w; // FCHS follows FMUL, even for NaNs.
    return {{v.x*float(scale),v.y*float(scale),v.z*float(scale)},float(-product)};
}

gpg::Vector3 ProjectPoint(const gpg::Matrix4& matrix,gpg::Vector3 p) {
    const auto& m=matrix.row;
    float v[4];
    for (int i=0;i<4;++i)
        v[i]=p.z*m[2][i]+(p.x*m[0][i]+p.y*m[1][i])+m[3][i];
    return {v[0]/v[3],v[1]/v[3],v[2]/v[3]};
}

gpg::Segment ProjectSegment(const gpg::Matrix4& m,gpg::Segment s) {
    return {ProjectPoint(m,s.a),ProjectPoint(m,s.b)};
}

void Frustum::Rebuild() {
    const size_t count=planes.size();
    equations.resize(count,{});
    negative.resize(count,{});
    positive.resize(count,{});
    for (size_t i=0;i<count;++i) {
        const auto& p=planes[i];
        auto n=p.normal;
        equations[i]={n.x,n.y,n.z,-p.distance};
        // SIMD masks use sign bits, including the sign of zero.
        std::uint32_t mask[4]{};
        for (int j=0;j<3;++j) mask[j]=std::signbit(n[j]) ? ~0u : 0;
        std::memcpy(&negative[i],mask,sizeof mask);
        for (auto& word:mask) word=~word;
        std::memcpy(&positive[i],mask,sizeof mask);
    }
}

void Frustum::Reset() {
    positive.ResetStorage();
    negative.ResetStorage();
    equations.ResetStorage();
    planes.ResetStorage();
}

} // namespace Moho::draw
