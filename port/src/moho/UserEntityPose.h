#pragma once
#include "UserUnit.h"

namespace Moho {
// Frame entities and units both retain the two published endpoint handles.
// Keep the slot on the owned frame object so hiding and ID reuse drop it
// together with the rest of that visible instance.
using UserPosePair=decltype(UserUnit::mPoses);
struct SSTIEntityVariableData;
class UserFrameEntity final : public UserEntity {
public:
    UserPosePair mPoses;
    bool mModelShown=false;                                                   // +0x1bb
};

bool RefreshUserPoses(UserEntity&,const SSTIEntityVariableData& previous,
                      const SSTIEntityVariableData& incoming,float displayScale);

inline UserPosePair* UserEntityPoses(UserEntity* e) {
    if (auto* unit=dynamic_cast<UserUnit*>(e)) return &unit->mPoses;
    if (auto* other=dynamic_cast<UserFrameEntity*>(e)) return &other->mPoses;
    return nullptr;
}
} // namespace Moho
