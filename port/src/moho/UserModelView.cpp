#include "UserModelView.h"
#include "UserEntityPose.h"
#include <algorithm>

namespace Moho {
UserModelBounds SampleModelBounds(const UserMesh& mesh) {
    return SampleModelBounds(mesh,mesh.PrimaryModel().get());
}

UserModelBounds SampleModelBounds(const UserMesh& mesh,const RScmResource* primary) {
    if (mesh.body && mesh.body->motion && mesh.body->motion->Sampled())
        return {mesh.body->motion->Box(),mesh.body->motion->Radius()};
    if (!primary) return {};
    const auto& source=*primary;
    auto scaled=source.Bounds();
    auto scale=mesh.Scale();
    for (int i=0;i<3;++i) {
        scaled.low[i]*=scale[i];
        scaled.high[i]*=scale[i];
    }
    return {draw::TransformBox(scaled,mesh.transform),
            source.Size()*std::max({scale.x,scale.y,scale.z})*.5f};
}

VTransform UserModelView::World(int bone) const {
    auto* poses=UserEntityPoses(record.object.get());
    if (!model || !poses || !(*poses)[1]) return VTransform::Load(record.data.mTransform28);
    // Update completed the render interpolation before exposing this instance.
    return VTransform::Load(model->pose.World(bone));
}

int UserModelView::FindBone(const char* name) const {
    return FindUserBone(record.object.get(),name);
}

int FindUserBone(UserEntity* entity,const char* name) {
    auto* poses=UserEntityPoses(entity);
    auto* pose=poses ? (*poses)[1].get() : nullptr;
    auto* skeleton=pose ? pose->Skeleton() : nullptr;
    return skeleton ? skeleton->FindBone(name) : -1;
}

gpg::Sphere UserModelView::Sphere() const {
    if (!model || !model->PrimaryModel()) return draw::InvalidSphere();
    auto v=SampleModelBounds(*model);
    return draw::LoadSphere(v.box.center,v.radius);
}

draw::Box3f UserModelView::Bounds(float fraction) const {
    if (model && model->PrimaryModel()) return draw::LoadBox(SampleModelBounds(*model).box);
    auto pose=record.pose.Interpolate(record.data,fraction);
    auto axes=draw::RotationAxes(pose.rotation);
    return draw::LoadBox({pose.position,{axes.row[0],axes.row[1],axes.row[2]},{.5f,.5f,.5f}});
}
} // namespace Moho
