#include "CollisionBeam.h"
#include "AiAttackerImpl.h"
#include "BlueprintType.h"
#include "EntityScript.h"
#include "InstanceCounter.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho {
namespace {
InstanceCounter beamCount{"class Moho::CollisionBeamEntity"};
} // namespace

CollisionBeam::CollisionBeam(Sim& sim) : Entity(sim,0x800) { beamCount.Update(1); }
CollisionBeam::CollisionBeam(Sim& sim,UnitWeapon& w,const LuaObject& table,EntId id)
    : Entity(sim,id,0x800),mInterval(1),mWeapon(&w),mEnabled(true) {
    CScriptObject::Attach(table);
    beamCount.Update(1);
}
CollisionBeam::~CollisionBeam() { beamCount.Update(-1); }
int CollisionBeam::InstanceCount() { return beamCount.Update(0); }

void CollisionBeam::RegisterReflection() {
    Entity::RegisterReflection();
    UnitWeapon::RegisterReflection();
    static BlueprintType<CollisionBeam> type("CollisionBeamEntity",".?AVCollisionBeamEntity@Moho@@",
        [](auto& t){ t.template Base<Entity>(); });
}
gpg::RType* CollisionBeam::GetClass() const { return gpg::RTYPE_Of<CollisionBeam>(); }
gpg::RRef CollisionBeam::GetDerivedObjectRef() { return {this,GetClass()}; }

VTransform CollisionBeam::WorldPose(int bone) const {
    auto result=VTransform::Load(mVariable.mTransform28);
    // The PC returns the far endpoint for every nonzero world-space
    // bone, including the -1 sentinel. Local space treats only 1 as far.
    if (bone!=0) {
        auto [w,x,y,z]=result.rotation;
        result.position.x+=((w*y+z*x)*2.f)*mLength;
        result.position.y+=((z*y-w*x)*2.f)*mLength;
        result.position.z+=(1.f-(y*y+x*x)*2.f)*mLength;
    }
    return result;
}
VTransform CollisionBeam::LocalPose(int bone) const {
    return {{1,0,0,0},{0,0,bone==1?0.f+mLength:0.f}};
}
void CollisionBeam::SetEnabled(bool enabled) {
    mEnabled=enabled;
    if (!enabled) return;
    mTicks=mInterval;
    if (mMonitoring) return;
    auto* weapon=mWeapon.Get();
    if (weapon && weapon->mUnit) {
        if (auto* attacker=dynamic_cast<CAiAttackerImpl*>(weapon->mUnit->mAttacker)) {
            attacker->Monitor(*weapon,this);
            mMonitoring=true;
        }
    }
}
int CollisionBeam::Update() {
    if (!mWeapon.Get() || !mParent.Get()) return -1;
    if (mEnabled) {
        mTicks=int(unsigned(mTicks)+1);
        if (mTicks>=mInterval) {
            CheckCollision();
            mTicks=0;
        }
    }
    return 1;
}
void CollisionBeam::ReleaseEmitter() {
    if (auto* e=mEmitter.Get();e && mSim && mSim->mEffects) mSim->mEffects->Destroy(*e);
    mEmitter.Set(nullptr);
}
} // namespace Moho
