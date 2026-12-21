#pragma once
#include "CollisionPrimitive.h"
#include "Entity.h"
#include "EntitySet.h"
#include "ResourceId.h"

namespace Moho {
class RMeshBlueprint;

struct ShieldCreationData {                                                   // 0x8a7f70
    Entity* mOwner=nullptr;
    LuaObject mTable;
    unsigned mArmy=0xff;
    ECollisionShape mShape=COLSHAPE_None;
    gpg::Vector3 mSize{};
    RResId mMesh;
    float mHealth=0,mRegenRate=0,mDamageAbsorb=0,mReflectChance=0;
    std::string mOwnerTexture;
};

struct PanelDef {                                                            // 0x8a7ef0
    Quaternionf mRotation{};
    RMeshBlueprint* mMesh=nullptr;
    unsigned mOrnament=0,mTick=0;
    bool mActive=false;
};

class Shield : public Entity {                                               // 0x138416c, 0x1384224
public:
    // A borrowed collision proxy has no ID or task of its own.
    explicit Shield(Sim&);
    struct ArchiveTag {};
    Shield(Sim&,ArchiveTag);                                                  // 0x8a84b0
    Shield(Sim&,const ShieldCreationData&);                                   // 0x8a8610
    ~Shield() override;                                                       // 0x8a89e0
    static int InstanceCount();                                              // 0x8ab8e0

    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x8a8120
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x8a8140

    int Update() override;                                                    // 0x8a8850
    void Activate();                                                           // 0x8ab030
    void Deactivate();                                                         // 0x8ab1b0
    void SetCollision(bool enabled);                                          // 0x8a9150
    void SetOwnerTexture(bool enabled);                                       // 0x8a9230
    void CreatePanels(const RResId&,const RResId&);                           // 0x8a8bb0
    void OnPanelImpact(gpg::Vector3);                                         // 0x8a8ea0
    void DeactivatePanels();                                                 // 0x8a90c0

    EntitySet mSeen;                                                          // +0x2d0
    ScopedWeakPtr<Entity> mOwner;                                             // +0x2f8
    float mReflectChance=0,mDamageAbsorb=0;                                   // +0x300, +0x304
    unsigned mReactivateTick=0;                                               // +0x308
    ECollisionShape mShape=COLSHAPE_None;                                     // +0x30c
    gpg::Vector3 mSize{};                                                     // +0x310
    gpg::fastvector_n<PanelDef,1> mPanels;                                    // +0x320
    std::string mOwnerTexture;                                                // +0x350
    bool mActive=false,mHasPanels=false,mRestoreOldHealth=false;              // +0x36c..36e
private:
    void SyncOwnerHealth(float);
};
} // namespace Moho
