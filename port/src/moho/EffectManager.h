#pragma once
#include "AbilityEffects.h"
#include "gpg/DListNode.h"
#include "gpg/Geometry.h"
#include <memory>
#include <string>

namespace Moho {
class CEffectManagerImpl;
class REmitterBlueprint;

// 0x735b70. Lua beams can carry their own texture and geometry without a
// registered beam blueprint. Unattached endpoints are world positions.
struct BeamParameters {
    Entity* entity=nullptr;
    int bone=-1,army=-1;
    gpg::Vector3 start{},end{};
    float lifetime=1,thickness=1,length=1; // The custom beam constructor skips lifetime.
    std::string texture;
    float color[4]{1,1,1,0};
    float uShift=0,vShift=0,repeat=0;
    int blend=3;
};

// Concrete emitters supply the particle simulation and pose operations.
// The link at +0x34 always belongs to one of the two manager rings.
class CEffectInstance : public IEffect, public gpg::DListNode {
public:
    ~CEffectInstance() override { Unlink(); }
    void Attach(Entity&) override=0;                                           // +0x3c
    virtual void Place(Entity&)=0;                                            // 0x73a930
    void Attach(Entity&,int bone) override=0;                                  // +0x40
    virtual void Place(Entity&,int bone)=0;                                   // 0x73a9c0
    virtual void Place(const gpg::Vector3&,const gpg::Vector3& direction)=0;   // 0x73a860
    void Update() override=0;                                                  // +0x44
};

class EmitterFactory {
public:
    virtual ~EmitterFactory()=default;
    virtual std::unique_ptr<CEffectInstance> Create(CEffectManagerImpl&,const gpg::Vector3&,
                                                    REmitterBlueprint&,int army,bool flag)=0;
};

class CEffectManagerImpl final : public IEffectManager {
public:
    explicit CEffectManagerImpl(Sim& sim,EmitterFactory* factory=nullptr)
        : CEffectManagerImpl(&sim,factory) {}
    explicit CEffectManagerImpl(Sim* sim,EmitterFactory* factory=nullptr)
        : mSim(sim),mFactory(factory) {}                                        // 0x74e200
    CEffectManagerImpl(const CEffectManagerImpl&)=delete;
    CEffectManagerImpl& operator=(const CEffectManagerImpl&)=delete;
    ~CEffectManagerImpl() override;
    Sim& GetSim() const {                                                      // 0x74e1b0
        if (!mSim) throw std::logic_error("effect manager has no simulation");
        return *mSim;
    }

    IEffect* CreateAtPosition(const gpg::Vector3&,const char*,int,bool) override;
    IEffect* CreateAttached(Entity&,int,const char*,int,bool) override;
    IEffect* CreateDetached(Entity&,int,const char*,int,bool) override;
    IEffect* CreateAt(const gpg::Vector3&,const gpg::Vector3&,const char*,int,bool) override;
    IEffect* CreateAtEntity(Entity&,const char*,int,bool) override;
    IEffect* CreateOnEntity(Entity&,const char*,int,bool) override;
    IEffect* CreateCustomBeam(const BeamParameters&) override;
    CEffectInstance* CreateBeam(RBeamBlueprint*,int) override;
    IEffect* CreateDetachedBeam(Entity&,int,Entity&,int,RBeamBlueprint*,int) override;
    IEffect* AttachBeam(Entity&,int,Entity&,int,RBeamBlueprint*,int) override;
    IEffect* CreateTrail(Entity&,int,const char*,int,bool) override;
    void CreateLightParticle(const gpg::Vector3&,const std::string&,const std::string&,
                             float,float,int) override;
    void Destroy(IEffect&) override;
    void Update() override;
    void Collect() override;

    // Both active and pending-deletion instances can still be referenced
    // by script tables when taking a checkpoint between simulation beats.
    template<class F> void ForEachEffect(F visit) const {
        for (auto* ring:{&mActive,&mExpired})
            for (auto* n=ring->mNext;n!=ring;n=n->mNext) visit(*static_cast<CEffectInstance*>(n));
    }

    unsigned mFidelity=2;                                                      // 0x15277f8
private:
    template<class Place> IEffect* Create(const char*,int,bool,Place,const gpg::Vector3* initial=nullptr);
    friend struct EffectManagerSerializer;
    Sim* mSim;
    EmitterFactory* mFactory;
    gpg::DListNode mActive,mExpired;                                           // +8, +0x10
};
} // namespace Moho
