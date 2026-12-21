#pragma once
#include "CollisionPrimitive.h"
#include "TransformReflect.h"
#include "DynamicLight.h"
#include "LuaObject.h"
#include "ResourceId.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace Moho {
class CIntel;
class CAniPose;
class CTextureScroller;
struct SPhysBody;
class Entity;
class RScmResource;

void SetEntityCollision(Entity&,std::unique_ptr<CColPrimitiveBase>);            // 0x761990, 0x761a90, 0x761b60

struct EntityPoseHistory {
    EntityPoseHistory() {                                                     // 0x75cb20, 0x75cb40
        for (auto& pose:poses) pose.rotation.w=1;
    }
    EntityPoseHistory(const EntityPoseHistory& other) : index(other.index) {
        for (unsigned i=0;i<25;++i) poses[i]=VTransform::Load(other.poses[i]);
    }
    EntityPoseHistory& operator=(const EntityPoseHistory&)=default;
    const VTransform& Past(int sample) const {                                 // 0x75eff0
        // The x86 subtraction wraps before the signed remainder.
        auto difference=std::int32_t(index-unsigned(sample));
        int slot=difference%25;
        return poses[slot<0?slot+25:slot];
    }
    VTransform poses[25]{};
    unsigned index=0;
};

// An entry borrows the simulation's spatial database and releases its
// membership before the collision shape is destroyed.
struct EntitySpatialState {
    EntitySpatialState();
    ~EntitySpatialState();
    std::unique_ptr<EntityPoseHistory> history;
    std::unique_ptr<CColPrimitiveBase> collision;
    std::unique_ptr<SpatialEntry> entry;
    gpg::AxisAlignedBox bounds{};
    CIntel* intel=nullptr;
    std::vector<std::shared_ptr<RScmResource>> lods;                           // Entity +0x2b8
    std::vector<DynamicLight> lights;                                         // Entity +0x27c

    RResId resource;                                                           // +0x218
    std::unique_ptr<CIntel> restoredIntel;                                     // +0x234 outside UnitLifecycle
    std::unique_ptr<CTextureScroller> scroller;                                 // +0x248
    std::unique_ptr<SPhysBody> body;                                           // +0x2a4 outside Unit
    std::shared_ptr<CAniPose> pose;                                            // +0x2ac
    LuaObject cachedPosition;                                                 // Entity +0x264
};
} // namespace Moho
