#pragma once
#include "AbilityEffects.h"
#include "Entity.h"
#include "ManyToOne.h"

namespace Moho {
class UnitWeapon;
enum ECollisionBeamEvent : int;

// A weapon owns the launching unit reference. The child entity and its
// optional emitter survive independently until each owner retires them.
class CollisionBeam final : public Entity, public ManyToOneBroadcaster<ECollisionBeamEvent> {
public:
    explicit CollisionBeam(Sim&);                                             // 0x758650
    CollisionBeam(Sim&,UnitWeapon&,const LuaObject&,EntId);                   // 0x758810
    ~CollisionBeam() override;
    static int InstanceCount();
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    static CollisionBeam* FromWeakHead(WeakLink** head) {
        return static_cast<CollisionBeam*>(CScriptObject::FromWeakHead(head));
    }
    VTransform WorldPose(int bone) const override;                             // 0x758940
    VTransform LocalPose(int bone) const override;                             // 0x758a30
    void SetEnabled(bool);                                                    // 0x758a80
    void CheckCollision();                                                    // 0x758b60
    int Update() override;                                                    // 0x758f70
    void ReleaseEmitter();                                                    // 0x758fd0

    float mUnknown2D0=0;
    int mInterval=0;
    float mLength=0;
    ScopedWeakPtr<IEffect> mEmitter;
    ScopedWeakPtr<UnitWeapon> mWeapon;
    int mTicks=0,mHitsPerCheck=1,mSpread=0;
    bool mEnabled=false,mMonitoring=false;
};
void BEAM_RegisterArchive();
} // namespace Moho
