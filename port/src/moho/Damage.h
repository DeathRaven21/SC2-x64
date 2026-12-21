#pragma once
#include "LuaBinder.h"
#include "SMinMax.h"
#include "ScopedWeakPtr.h"
#include "ScriptObject.h"
#include "gpg/Geometry.h"
#include <limits>
#include <memory>

namespace Moho {
class Entity;
class Sim;
class Unit;
float UnitArmorMultiplier(const Unit&,const std::string& type);                 // 0x79caf0

class CDamage : public CScriptObject {                                       // 0x13803a8
public:
    enum EMethod { SINGLE_TARGET, AREA_EFFECT, RING_EFFECT };
    explicit CDamage(Sim&);                                                   // 0x865b10
    CDamage(const CDamage&);                                                  // 0x864330, no Lua table on copy
    ~CDamage() override;                                                     // 0x72a840
    CDamage& operator=(const CDamage&)=delete;
    gpg::RType* GetClass() const override;                                    // 0x8642f0
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x864310
    static void RegisterReflection();
    static int InstanceCount();
    float Absorption(Entity&) const;                                          // 0x867d90
    int Apply(Sim&) const;                                                    // 0x8653a0
    int Force(Sim&) const;                                                    // 0x865410
    bool Deal(Sim&) const;                                                    // 0x8647b0

    // The original fills Method and Origin at the call site.
    EMethod mMethod=SINGLE_TARGET;
    ScopedWeakPtr<Entity> mInstigator,mTarget;
    SMinMax<float> mMinMaxRadius{};
    gpg::Vector3 mOrigin{};
    float mAmount=std::numeric_limits<float>::quiet_NaN();
    std::string mType;
    bool mDamageFriendly=false,mDamageNeutral=true,mDamageSelf=false;
    gpg::Vector3 mVector{};
private:
    CDamage();
};

void RegisterShield(Sim&,Entity*);                                           // 0x8ad270
void UnregisterShield(Sim&,Entity*);                                         // 0x8ad250

LuaMetatableFactory& DamageMethods();                                        // 0x1577dd4
class DamageLuaBindings {
public:
    explicit DamageLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
