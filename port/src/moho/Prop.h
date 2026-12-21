#pragma once
#include "Entity.h"
#include "NavigationAgent.h"

namespace Moho {
class RPropBlueprint;
// The builder obtains a Prop through Entity slot +0x18.
class Prop : public Entity {                                                  // 0x137bf74
public:
    using Entity::Entity;
    Prop()=default;
    explicit Prop(Sim&);                                                      // 0x806e80 archive shell
    void RestoreBoundedHandle();                                              // 0x876e58

    ~Prop() override;                                                         // 0x806f30
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x806be0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x806c00
    RPropBlueprint* GetPropBlueprint() const;                                 // 0x806c20
    float GetUniformScale() const;                                             // 0x806c40
    bool HasUnitMotion() const { return false; }                               // 0x806c50
    void AddBoundedProp(float priority);                                      // 0x80a850
    float Materialize(float amount);                                          // 0x807430
    void Kill(Entity* instigator,const char* reason,float overkill);           // 0x807400
    void HandleDestructiveCollision(Unit*);                                    // 0x807700
    bool HasContact() const { return bool(mContact); }
    void ClearContact() { mContact.reset(); }                                 // 0x8076d0
private:
    friend class UnitContactIndex;
    friend Prop* CreateProp(Sim&,RPropBlueprint*,const VTransform&,float,bool,SimArmy*);
    std::unique_ptr<NavigationAgent> mContact;                                 // +0x2e8
public:
    float mReclaimMass=0;                                                     // +0x2cc
    bool mKilled=false;                                                      // +0x2e4
    bool mFootprintMarked=false;                                              // +0x2e5
    bool mObstacleInstalled=false;                                            // +0x2e6
private:
    bool OwnsBoundedHandle() const;
    bool mCounted=false;                                                      // active native prop
public:
    float mReclaimEnergy=0;                                                   // +0x2d0
    float mReclaimTime=0;                                                     // +0x2d4
    int mBoundedHandle=-1;                                                     // +0x2d8
    int mPriority=0,mPriorityTick=0;                                           // +0x2dc, +0x2e0
};
} // namespace Moho
