#pragma once
#include "UserMesh.h"

namespace Moho {

struct UserModelBounds {
    draw::Box3f box;
    float radius;
};
UserModelBounds SampleModelBounds(const UserMesh&);
UserModelBounds SampleModelBounds(const UserMesh&,const RScmResource* primary);

// The script camera also resolves names before there is a prepared model.
int FindUserBone(UserEntity*,const char* name);                               // 0xaab9e0

// Borrowed for the current prepared view. Bone names come from the player's
// current endpoint, while a bone's world transform comes from the render pose.
struct UserModelView {
    const UserFrameReceiver::Record& record;
    UserMesh* model;

    VTransform World(int bone) const;                                         // 0xaab920
    int FindBone(const char* name) const;                                     // 0xaab9e0
    gpg::Sphere Sphere() const;                                               // 0xaac9c0
    draw::Box3f Bounds(float fraction) const;                                 // 0xaacac0
};
} // namespace Moho
