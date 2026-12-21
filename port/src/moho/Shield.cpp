#include "Shield.h"
#include "BuildOccupancy.h"
#include "Damage.h"
#include "EntityDB.h"
#include "EntityDisplay.h"
#include "EntityMesh.h"
#include "EntityOrnament.h"
#include "EntityScript.h"
#include "EntitySpatial.h"
#include "InstanceCounter.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter shieldCount{"class Moho::Shield"};

EntId Reserve(Sim& sim,unsigned army) {
    if (!sim.mEntities || !sim.mOccupancy || !sim.mOccupancy->db)
        throw std::logic_error("shield creation requires entity and spatial databases");
    return sim.mEntities->Allocate((army|0x400u)<<20);
}
} // namespace

int Shield::InstanceCount() { return shieldCount.Update(0); }

Shield::Shield(Sim& sim) : Entity(&sim) {
    mUnknown1D8=COLLISIONTEST_Shield;
    if (sim.mEntities) mSeen.MoveToTailOf(&sim.mEntities->mEntitySets);
    shieldCount.Update(1);
}
Shield::Shield(Sim& sim,ArchiveTag) : Entity(sim,0x800) {
    shieldCount.Update(1);
}
Shield::Shield(Sim& sim,const ShieldCreationData& data)
    : Entity(sim,Reserve(sim,data.mArmy),0x800),mOwner(data.mOwner),
      mReflectChance(gpg::LoadX87(data.mReflectChance)),mDamageAbsorb(gpg::LoadX87(data.mDamageAbsorb)),
      mShape(data.mShape),mSize(data.mSize),mOwnerTexture(data.mOwnerTexture) {
    mSeen.MoveToTailOf(&sim.mEntities->mEntitySets);
    mUnknown1D8=COLLISIONTEST_Shield;
    SetCollision(true);
    SetEnemyVisibility(*this,VIZMODE_Intel);
    SetNeutralVisibility(*this,VIZMODE_Intel);
    SetEntityMesh(*this,data.mMesh,nullptr,true,1);
    auto& hp=mVariable.mUnknown1C;
    hp[1]=hp[0]=gpg::LoadX87(data.mHealth);
    hp[2]=gpg::LoadX87(data.mRegenRate);
    SetOwnerTexture(true);
    CScriptObject::Attach(data.mTable);
    RegisterShield(sim,this);
    mActive=true;
    shieldCount.Update(1);
}

Shield::~Shield() {
    SetOwnerTexture(false);
    UnregisterShield(*mSim,this);
    shieldCount.Update(-1);
}

void Shield::SetCollision(bool enabled) {
    if (!enabled || mShape==COLSHAPE_None) {
        SetEntityCollision(*this,nullptr);
    } else if (mShape==COLSHAPE_Box) {
        draw::Box3f box{{},{{1,0,0},{0,1,0},{0,0,1}},mSize};
        SetEntityCollision(*this,std::make_unique<DColPrimBox>(box,gpg::Vector3{}));
    } else if (mShape==COLSHAPE_Sphere) {
        SetEntityCollision(*this,std::make_unique<DColPrimSphere>(gpg::Sphere{{},mSize.z},gpg::Vector3{}));
    }
}

void Shield::SetOwnerTexture(bool enabled) {
    auto* owner=mOwner.Get();
    if (!owner || mOwnerTexture.empty()) return;
    if (enabled) SetEntityTextureSet(*owner,mOwnerTexture);
    else SetEntityTextureSet(*owner,"Base");
}

void Shield::SyncOwnerHealth(float amount) {
    auto* owner=mOwner.Get();
    if (auto* unit=owner ? owner->AsUnit() : nullptr)
        unit->mUnitVariable.mUnknown2C[1]=gpg::LoadX87(amount);
}

void Shield::DeactivatePanels() {
    if (!mHasPanels) return;
    for (auto& panel:mPanels) {
        panel.mActive=false;
        panel.mTick=0;
        if (panel.mOrnament) {
            RemoveOrnament(*this,panel.mOrnament);
            panel.mOrnament=0;
        }
    }
}

int Shield::Update() {
    auto& hp=mVariable.mUnknown1C;
    if (!mActive) {
        if (mReactivateTick && mReactivateTick<=unsigned(mSim->mTick)) {
            SetCollision(true);
            SetEntityDisplayFlag(*this,true);
            if (!mRestoreOldHealth) SetHealth(gpg::LoadX87(hp[1]));
            SetOwnerTexture(true);
            CallEntityMethod(*this,"OnShieldActivate");
            mReactivateTick=0;
            mRestoreOldHealth=false;
            mActive=true;
        }
        return 1;
    }
    if (hp[2]>0 && hp[1]>hp[0]) {
        AdjustHealth(this,hp[2]*.1f);
        SyncOwnerHealth(hp[0]);
    }
    if (mHasPanels) {
        unsigned tick=unsigned(mSim->mTick);
        for (auto& panel:mPanels) {
            if (!panel.mActive || panel.mTick+40u>=tick) continue;
            panel.mActive=false;
            panel.mTick=0;
            RemoveOrnament(*this,panel.mOrnament);
            panel.mOrnament=0;
        }
    }
    return 1;
}
} // namespace Moho
