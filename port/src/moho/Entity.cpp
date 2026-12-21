#include "Entity.h"
#include "EntitySpatial.h"
#include "PhysBody.h"
#include "EntityDB.h"
#include "InstanceCounter.h"
#include "Prop.h"
#include "SimArmy.h"
#include "EntityBlueprint.h"
#include "MatrixOps.h"
#include "RotationMath.h"
#include "ScmResource.h"
#include "AniSkel.h"
#include "gpg/Str.h"
#include <cstring>

namespace Moho {
namespace {
InstanceCounter entityCount{"class Moho::Entity"};
gpg::Vector3 CollisionCenter(const REntityBlueprint& bp) {
    return {bp.mCollisionOffsetX,bp.mCollisionOffsetY+bp.mSizeY*0.5f,bp.mCollisionOffsetZ};
}
VTransform Align(const VTransform& frame,const VTransform& local) {             // 0x76c0c0
    auto [w,x,y,z]=local.rotation;
    auto q=draw::Multiply(frame.rotation,{w,-x,-y,-z});
    auto [a,b,c]=local.position;
    auto p=q.Rotate({-a,-b,-c})+frame.position;
    return {q,p};
}
} // namespace

Entity::LiveCount::LiveCount() { entityCount.Update(1); }
Entity::LiveCount::~LiveCount() { entityCount.Update(-1); }

Entity::Entity(Sim* sim,CTaskThread* thread) : CTask(thread),mSim(sim) {}
Entity::Entity(Sim& sim,const LuaObject& prototype)
    : CScriptObject(prototype),CTask(nullptr),mSim(&sim) {}
Entity::~Entity() {
    // Archive shells and borrowed test entities have no ID to release.
    if (mRegistered) mSim->mEntities->Release(mConstant.mEntity);
    // The original interleaves owned spatial components with direct members.
    // Motion teardown runs after the mesh list and pose, with physics, lights
    // and intel still available. The scroller and sensors then follow lights.
    if (mSpatial) {
        decltype(mSpatial->lods){}.swap(mSpatial->lods);
        mSpatial->pose.reset();
    }
    mMotion.reset();
    if (mSpatial) mSpatial->body.reset();
    std::string{}.swap(mStatsName);
    if (mSpatial) decltype(mSpatial->lights){}.swap(mSpatial->lights);
}
int Entity::InstanceCount() { return entityCount.Update(0); }

std::string Entity::Describe() const {
    auto address=static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(this));
    return gpg::STR_Printf("Entity %s at %08llx",GetBlueprintId(),address);
}

Prop* Entity::AsProp() { return dynamic_cast<Prop*>(this); }
unsigned Entity::ArmyIndex() const { return mArmy ? mArmy->mConstant.mIndex : ~0u; }

const char* Entity::BoneName(int index) const {
    const auto& mesh=mVariable.mScmResource;
    if (!mesh || !mesh->Skeleton()) return nullptr;
    const auto& bones=mesh->Skeleton()->Bones();
    return unsigned(index)<bones.size() ? bones[index].name.c_str():nullptr;
}

int Entity::FindBone(const char* name) const {
    const auto& mesh=mVariable.mScmResource;
    if (mesh && mesh->Skeleton() && name) {
        int i=mesh->Skeleton()->FindBone(name);
        if (i>=0) return i;
    }
    return name && !std::strcmp(name,"-2") ? -2 : -1;
}

gpg::Vector3 Entity::GetVelocity() const {
    return (mVariable.mTransform28.position-mVariable.mTransform44.position)*mVariable.mUnknown60;
}

VTransform Entity::LocalPose(int bone) const {
    if (bone>=0 && mVariable.mScmResource) {
        const auto& skel=mVariable.mScmResource->Skeleton();
        if (skel && unsigned(bone)<skel->Bones().size()) {
            auto p=skel->Bones()[bone].inverse.Inverse();
            auto scale=mVariable.mUnknown0C;
            p.position.x*=scale.x;
            p.position.y*=scale.y;
            p.position.z*=scale.z;
            return VTransform::Load(p);
        }
    }
    VTransform result{{1,0,0,0},{}};
    if (bone==-1 && mConstant.mBlueprint) result.position=CollisionCenter(*mConstant.mBlueprint);
    return result;
}

VTransform Entity::WorldPose(int bone) const {
    const auto& p=mVariable.mTransform28;
    if (bone>=0) return draw::Compose(p,LocalPose(bone));
    if (bone==-1 && mConstant.mBlueprint)
        return {Quaternionf::Load(p.rotation),p.position+p.rotation.Rotate(CollisionCenter(*mConstant.mBlueprint))};
    return VTransform::Load(p);
}

VTransform Entity::AttachedTransform() const {
    auto local=LocalPose(mBone);
    auto* parent=mParent.Get();
    if (!parent) return VTransform::Load(mVariable.mTransform28);
    auto frame=draw::Compose(parent->WorldPose(mParentBone),mAttachOffset);
    auto result=Align(frame,local);
    // The translation is calculated using the product before normalization.
    draw::Normalize(result.rotation);
    return result;
}

void Entity::SetPending(const VTransform& p,float scale) {
    mPendingCoords=VTransform::Load(p);
    mPendingScale=scale;
    if (mDirty.Empty() && mSim) mDirty.MoveToTailOf(&mSim->mDirty);
}

void Entity::AddLight(const DynamicLight& light) {
    if (!mSpatial) mSpatial=std::make_unique<EntitySpatialState>();
    AppendDynamicLight(mSpatial->lights,light);
}

void Entity::SetMotion(std::unique_ptr<EntityMotion> motion) {
    mMotion=std::move(motion);
    if (mMotion) mMotion->Attach(*this);
    Wake(0,false);
}

int Entity::Update() {
    if (mParent.Get()) return 1;
    if (!mMotion) return kTaskWait;
    mMotion->Tick(*this);
    return 1;
}

int Entity::Execute() {
    if (mPreTick) mPreTick->Tick();
    if (auto* parent=mParent.Get()) {
        if (parent->mLastTick==mLastTick) return kTaskAbortTick;
        SetPending(AttachedTransform(),1.f);
    }
    if (!mSim) return kTaskWait;
    mLastTick=mSim->mTick;
    return Update();
}
} // namespace Moho
