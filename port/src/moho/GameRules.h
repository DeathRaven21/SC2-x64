#pragma once
#include "Blueprint.h"
#include "InstanceCounter.h"
#include "ResourceId.h"
#include "EntityCategory.h"
#include "gpg/Archive.h"
#include <type_traits>
#include <map>

namespace Moho {
class RUnitBlueprint;
class REntityBlueprint;
class REffectBlueprint;
class RVendorBlueprint;
class RVendorCostumeItemBlueprint;
class RVendorWeaponItemBlueprint;
struct SRuleFootprintsBlueprint;
template<class T> using BlueprintIndex=std::map<std::string,T*>;
class RWeaponBlueprint;
class RMeshBlueprint;
class RPlatoonBlueprint;
class RPropBlueprint;
class RProjectileBlueprint;
class RAiSkirmishItemBlueprint;
class RAiSkirmishEngineerBlueprint;
class RAiSkirmishFactoryBlueprint;
class RAiSkirmishFormBlueprint;
class RAiSkirmishResponseBlueprint;
class RAiSkirmishBaseBlueprint;
class RAiSkirmishArchetypeBlueprint;
class REmitterBlueprint;
class RBeamBlueprint;
class RTrailBlueprint;
class RAbilityBlueprint;
class RAnimTreeBlueprint;
class RRawAnimBlueprint;
class RAnimPackBlueprint;
class REntityCostumeBlueprint;
class REntityCostumeSetBlueprint;

// The original interface at 0x135eaf4 is abstract. ISpec represents its
// ordinal and script operations. The catalog supplies the lookups below.
// Returning null represents a miss, as for a catalog without that type.
class RRuleGameRules : public ISpec {
    static InstanceCounter& Counter() {                                        // 0x5d62d0
        static InstanceCounter counter{"class Moho::RRuleGameRules"};
        return counter;
    }
public:
    RRuleGameRules() { Counter().Update(1); }                                  // 0x5b38d0
    RRuleGameRules(const RRuleGameRules&)=delete;
    RRuleGameRules& operator=(const RRuleGameRules&)=delete;
    ~RRuleGameRules() override { Counter().Update(-1); }                        // 0x5d6290 / 0x5d63c0
    static int InstanceCount() { return Counter().Update(0); }
    virtual RMeshBlueprint* FindMesh(const RResId&) { return nullptr; }        // +0x44
    virtual REmitterBlueprint* FindEmitter(const std::string&) { return nullptr; } // +0x4c
    virtual RBeamBlueprint* FindBeam(const RResId&) { return nullptr; }        // +0x54
    virtual RTrailBlueprint* FindTrail(const std::string&) { return nullptr; } // +0x58
    virtual RAbilityBlueprint* FindAbility(const RResId&) { return nullptr; }  // +0x9c
    virtual RAnimTreeBlueprint* FindAnimTree(const RResId&) { return nullptr; } // +0xa0
    virtual RRawAnimBlueprint* FindRawAnim(const RResId&) { return nullptr; }  // +0xa4
    virtual RAnimPackBlueprint* FindAnimPack(const RResId&) { return nullptr; } // +0xa8
    virtual REntityCostumeBlueprint* FindCostume(const RResId&) { return nullptr; } // +0xb0
    virtual REntityCostumeSetBlueprint* FindCostumeSet(const RResId&) { return nullptr; } // +0xb4
    virtual RPlatoonBlueprint* FindPlatoon(const RResId&) { return nullptr; }  // +0x80
    virtual RPropBlueprint* FindProp(const RResId&) { return nullptr; }                   // +0x40
    virtual RProjectileBlueprint* FindProjectile(const RResId&) { return nullptr; }       // +0x48
    virtual RAiSkirmishItemBlueprint* FindSkirmishItem(const RResId&) { return nullptr; } // +0x70
    virtual RAiSkirmishEngineerBlueprint* FindSkirmishEngineer(const RResId&) { return nullptr; }// +0x74
    virtual RAiSkirmishFactoryBlueprint* FindSkirmishFactory(const RResId&) { return nullptr; }// +0x78
    virtual RAiSkirmishFormBlueprint* FindSkirmishForm(const RResId&) { return nullptr; } // +0x7c
    virtual RAiSkirmishResponseBlueprint* FindSkirmishResponse(const RResId&) { return nullptr; }// +0x88
    virtual RAiSkirmishBaseBlueprint* FindSkirmishBase(const RResId&) { return nullptr; } // +0x94
    virtual RAiSkirmishArchetypeBlueprint* FindSkirmishArchetype(const RResId&) { return nullptr; }// +0x98
    virtual RUnitBlueprint* FindUnit(const RResId&) { return nullptr; }         // +0x3c
    virtual RWeaponBlueprint* FindWeapon(const RResId&) { return nullptr; }     // +0xac
    virtual EntityCategory ParseCategory(const char*) { return {}; }            // +0xcc
    virtual RBlueprint* AtOrdinal(int) const { return nullptr; }               // +0x1c
    virtual const SRuleFootprintsBlueprint* Footprints() const { return nullptr; } // +0x20
    virtual REntityBlueprint* FindEntity(const RResId&) { return nullptr; }     // +0x38
    virtual REmitterBlueprint* FindEmitterId(const RResId&) { return nullptr; } // +0x50
    virtual RTrailBlueprint* FindTrailId(const RResId&) { return nullptr; }     // +0x5c
    virtual REffectBlueprint* FindEffect(const RResId&) { return nullptr; }     // +0x60
    virtual RVendorBlueprint* FindVendor(const RResId&) { return nullptr; }     // +0xb8
    virtual RVendorCostumeItemBlueprint* FindVendorCostumeItem(const RResId&) { return nullptr; } // +0xbc
    virtual RVendorWeaponItemBlueprint* FindVendorWeaponItem(const RResId&) { return nullptr; }   // +0xc0
    virtual unsigned UnitCount() const { return 0; }                           // +0xc4
    virtual const BlueprintIndex<RUnitBlueprint>* Units() const { return nullptr; } // +0x28
    virtual const BlueprintIndex<RProjectileBlueprint>* Projectiles() const { return nullptr; } // +0x30
    virtual const BlueprintIndex<RPropBlueprint>* Props() const { return nullptr; } // +0x2c
    virtual const BlueprintIndex<RMeshBlueprint>* Meshes() const { return nullptr; } // +0x34
    virtual const BlueprintIndex<RAiSkirmishEngineerBlueprint>* SkirmishEngineers() const { return nullptr; } // +0x64
    virtual const BlueprintIndex<RAiSkirmishFactoryBlueprint>* SkirmishFactories() const { return nullptr; } // +0x68
    virtual const BlueprintIndex<RAiSkirmishFormBlueprint>* SkirmishForms() const { return nullptr; } // +0x6c
    virtual const BlueprintIndex<RAiSkirmishResponseBlueprint>* SkirmishResponses() const { return nullptr; } // +0x84
    virtual const BlueprintIndex<RAiSkirmishBaseBlueprint>* SkirmishBases() const { return nullptr; } // +0x8c
    virtual const BlueprintIndex<RAiSkirmishArchetypeBlueprint>* SkirmishArchetypes() const { return nullptr; } // +0x90
    virtual const EntityCategory& LookupCategory(const char*) const {           // +0xc8
        static const EntityCategory empty;
        return empty;
    }
    virtual void Collect() {}                                                 // +0x04
    virtual void ResetScriptState() {}                                        // +0x08
    virtual void AttachState(lua_State*) {}                                   // +0x0c
    virtual void UpdateState(lua_State*) {}                                   // +0x10
    virtual void DetachState(lua_State*) {}                                   // +0x14
};

inline void RegisterGameRules() {                                              // 0x106a310
    struct RulesInfo final : gpg::RType {
        RulesInfo() {                                                         // 0x5b75b0
            gpg::RTYPE_Register(&typeid(RRuleGameRules),this,".?AVRRuleGameRules@Moho@@");
        }
        void Init() override { mSize=sizeof(RRuleGameRules); Finish(); }      // 0x5b7610
        const char* GetName() const override { return "RRuleGameRules"; }     // 0x5b7620
    };
    static RulesInfo type;
}

inline RRuleGameRules* ReadGameRules(gpg::ReadArchive& in,gpg::RRef* owner) {   // 0x54dce0
    auto* tracked=in.ReadPointer(owner);
    if (!tracked->mObj) return nullptr;
    auto ref=gpg::REF_UpcastStatic({tracked->mObj,tracked->mType},gpg::RTYPE_Of<RRuleGameRules>());
    return static_cast<RRuleGameRules*>(ref.mObj);
}

inline void WriteGameRules(gpg::WriteArchive& out,RRuleGameRules* rules,gpg::RRef* owner) {
    out.WritePointer(gpg::REF_MakeDynamic(rules),gpg::kTrackUnowned,owner);    // 0x54e250, 0x54dd40
}

// Construction of catalog objects stores the rules reference and the name.
// The catalog already owns the object, so the archive skips its fields.
// Abilities override both member pointers with their separate rules and ID.
template<class T,auto Lookup,bool Resolve=false,auto Rules=&T::mSpec,auto Name=&T::mBlueprintId>
void RegisterBlueprintArchive() {
    RegisterGameRules();
    static gpg::SerSaveConstructHelper<T> save(
        [](gpg::WriteArchive* out,void* p,int,gpg::RRef*,gpg::SerSaveConstructResult* result) {
            auto& value=*static_cast<T*>(p);
            gpg::RRef owner{};
            auto* rules=dynamic_cast<RRuleGameRules*>(value.*Rules);
            if (!rules && value.*Rules) throw std::runtime_error("blueprint requires game rules");
            WriteGameRules(*out,rules,&owner);
            auto& name=value.*Name;
            if constexpr (std::is_same_v<std::decay_t<decltype(name)>,RResId>)
                out->WriteString(name.mName);
            else out->WriteString(name);
            result->mState=gpg::kTrackOwned;
            result->mSaveFields=false;
        });
    static gpg::SerConstructHelper<T> load(
        [](gpg::ReadArchive* in,int,gpg::RRef*,gpg::SerConstructResult* result) {
            gpg::RRef owner{};
            auto* rules=ReadGameRules(*in,&owner);
            std::string name;
            in->ReadString(&name);
            // An invalid rules reference would dereference null in the x86 loader.
            if (!rules) throw std::runtime_error("missing blueprint game rules");
            if constexpr (Resolve) rules->ResolveName(name);
            // Preserve the type of the lookup result. In particular, the
            // weapon vendor item archive requests a costume item at +0xbc.
            auto* found=[&] {
                if constexpr (std::is_invocable_v<decltype(Lookup),RRuleGameRules&,const std::string&>)
                    return (rules->*Lookup)(name);
                else return (rules->*Lookup)(RResId(name.c_str()));           // 0x54eed0
            }();
            result->SetOwned(gpg::REF_MakeDynamic(found),1);
        },
        [](void* p) { delete static_cast<T*>(p); });
}
} // namespace Moho
