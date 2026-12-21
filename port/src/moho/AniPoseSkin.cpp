#include "SkinAxes.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
Quaternionf SkinRotation(const Quaternionf& world,const Quaternionf& inverse) {
    const auto [w,x,y,z]=world;
    const auto [s,u,v,t]=inverse;
    Quaternionf q{(-t*z-v*y)+(w*s-x*u),
                  (-v*z+y*t)+(w*u+x*s),
                  (u*z+y*s)+(w*v-x*t),
                  (s*z-y*u)+(w*t+x*v)};
    float n=(q.w*q.w+q.y*q.y)+(q.z*q.z+q.x*q.x);
    // CMPNEQPS masks infinite lengths. A zero quaternion still divides.
    if (n==std::numeric_limits<float>::infinity()) return {};
    float length=std::sqrt(n);
    return {q.w/length,q.x/length,q.y/length,q.z/length};
}
} // namespace

bool CAniPose::GetSkinMatrix(int index,float scale,SkinMatrix& result) {
    auto* bone=Bone(index);
    if (!bone || !bone->IsVisible()) return false;
    const auto* source=SourceBone(index);
    if (!source) return false;
    const auto& inverse=source->inverse;
    const auto& world=bone->World();
    const auto delta=inverse.position*scale;
    const auto parent=draw::SkinAxes(world.rotation);
    const auto skin=draw::SkinAxes(SkinRotation(world.rotation,inverse.rotation));
    for (int i=0;i<3;++i) {
        auto r=parent.row[i];
        float t=delta.z*r.z+(delta.y*r.y+delta.x*r.x)+world.position[i];
        auto v=skin.row[i]*scale;
        result.row[i]={v.x,v.y,v.z,t};
    }
    return true;
}
} // namespace Moho
