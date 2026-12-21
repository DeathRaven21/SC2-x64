#pragma once
#include "ParticleTexture.h"
#include "ScopedWeakPtr.h"
#include "ScriptObject.h"
#include <vector>
#include <string>
#include <stdexcept>

namespace Moho {
struct SEfxCurve;
struct BeamParameters;
class Entity;
class Sim;
class Unit;
class RBeamBlueprint;
class CEffectInstance;
struct RAbilityBlueprintEffectDefinition;

// 0x154c5f8. Each returned effect is owned by the manager. A task can retain
// a weak link until deactivation and effects can disappear in the meantime.
class IEffect : public CScriptObject {
public:
    static IEffect* FromWeakHead(WeakLink** head) {
        return static_cast<IEffect*>(CScriptObject::FromWeakHead(head));
    }
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<IEffect>(); } // 0x735cb0
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }     // 0x735cd0
    virtual void SetTexture(unsigned,const char*) {}                          // 0x735d00
    virtual const std::string* TextureName(unsigned) const { return nullptr; } // 0x735d10
    virtual ParticleTexturePtr Texture(unsigned) const { return {}; }          // 0x735d20
    virtual float Parameter(unsigned) const { return 0; }                     // 0x735d30
    virtual gpg::Vector3 Vector(unsigned) const { return {}; }                 // 0x735d40
    virtual gpg::Vector4 Color(unsigned) const { return {}; }                  // 0x735d70
    virtual SEfxCurve* Curve(unsigned) { return nullptr; }                     // 0x735de0
    virtual void SetVector(unsigned,const gpg::Vector3&) {}                    // 0x735e00
    virtual void SetParameter(unsigned,float) {}                              // 0x735df0
    virtual void SetParameters(unsigned,const float*,unsigned) {}             // 0x735e10
    virtual void SetCurve(unsigned,const SEfxCurve&) {}                        // 0x735e20
    using CScriptObject::Attach;
    virtual void Attach(Entity&) {}                                           // 0x735e30
    virtual void Attach(Entity&,int) {}                                       // 0x735e40
    virtual void Update() {}                                                  // 0x735e50
};

// These are the effect calls on the controller at Sim +0x8c8. The beat
// driver handles the same controller's post-recon and post-entity methods.
class IEffectManager {
public:
    virtual ~IEffectManager()=default;
    virtual IEffect* CreateAttached(Entity&,int,const char*,int,bool)=0;      // +0x0c
    virtual IEffect* CreateDetached(Entity&,int,const char*,int,bool)=0;      // +0x10
    virtual void Destroy(IEffect&)=0;                                        // +0x3c
    virtual void Update() { throw std::logic_error("effect update service missing"); } // +0x38
    virtual void Collect() { throw std::logic_error("effect cleanup service missing"); } // +0x40
    virtual IEffect* CreateAtEntity(Entity&,const char*,int,bool) {             // +0x18
        throw std::logic_error("effect placement service missing");
    }
    virtual IEffect* CreateOnEntity(Entity&,const char*,int,bool) {             // +0x1c
        throw std::logic_error("entity emitter service missing");
    }
    virtual IEffect* AttachBeam(Entity&,int,Entity&,int,RBeamBlueprint*,int) { // +0x2c
        throw std::logic_error("beam service missing");
    }
    virtual IEffect* CreateTrail(Entity&,int,const char*,int,bool) {          // +0x30
        throw std::logic_error("trail service missing");
    }
    virtual CEffectInstance* CreateBeam(RBeamBlueprint*,int) {                // +0x20
        throw std::logic_error("beam creation service missing");
    }
    virtual IEffect* CreateDetachedBeam(Entity&,int,Entity&,int,RBeamBlueprint*,int) { // +0x28
        throw std::logic_error("detached beam service missing");
    }
    virtual IEffect* CreateAt(const gpg::Vector3&,const gpg::Vector3&,const char*,int,bool) { // +0x14
        throw std::logic_error("directed emitter service missing");
    }
    virtual IEffect* CreateCustomBeam(const BeamParameters&) {                 // +0x24
        throw std::logic_error("custom beam service missing");
    }
    virtual IEffect* CreateAtPosition(const gpg::Vector3&,const char*,int,bool) { // +0x08
        throw std::logic_error("position emitter service missing");
    }
    virtual void CreateLightParticle(const gpg::Vector3&,const std::string&,
                                     const std::string&,float,float,int) {     // +0x34
        throw std::logic_error("light particle service missing");
    }
};

using AbilityEffects=std::vector<ScopedWeakPtr<IEffect>>;
void EmitAbilityEffects(Sim&,Unit&,const std::vector<RAbilityBlueprintEffectDefinition>&,
                        AbilityEffects* saved);                               // 0x6b2380
void RemoveAbilityEffects(Sim&,AbilityEffects&);                              // 0x6b19b5
} // namespace Moho
