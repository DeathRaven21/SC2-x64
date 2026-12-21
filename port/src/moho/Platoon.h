#pragma once
#include "AiLuaEnums.h"
#include "EntitySet.h"
#include "EntityCategory.h"
#include "ScriptObject.h"
#include <memory>
#include <string>
#include <vector>

namespace gpg { struct Vector3; }

namespace Moho {
enum EThreatType : int;
class CPlatoon;
class RootPlatoonTask;
class AiSkirmishBase;
class AiSkirmishItem;
class LuaMetatableFactory;
LuaMetatableFactory& PlatoonMethods();                                         // 0x1577dcc
class Sim;
class SimArmy;
enum EAlliance : int;

class CSquad : public UnitSet {
public:
    CSquad()=default;                                                         // 0x83fe70
    CSquad(Sim&,ESquadClass,const char* formation);                            // 0x83fed0
    CSquad(const CSquad&)=delete;
    CSquad& operator=(const CSquad&)=delete;
    ~CSquad()=default;                                                       // 0x83ffd0
    UnitSet Units() const { return *this; }                                   // 0x83f8f0
    ESquadClass Class() const { return mClass; }                              // 0x83f910
    gpg::Vector3 Position() const;                                            // 0x840080
    float MinGuardScanRadius() const;                                         // 0x840180
    float MaxRange() const;                                                   // 0x8401e0
    float MinRange() const;                                                   // 0x8402a0
    bool Contains(Unit&) const;                                               // 0x840370
    void Remove(Unit&);                                                       // 0x8403a0
    void Remove(const UnitSet&);                                              // 0x840420
    void Add(CPlatoon&,const UnitSet&);                                       // 0x840450
    int Count(const char* blueprint) const;                                    // 0x8404a0
    int Count(const EntityCategory&) const;                                   // 0x840530
    void Select(const char* blueprint,int limit,UnitSet& out) const;           // 0x8405c0
    void Select(const EntityCategory&,int limit,UnitSet& out) const;           // 0x840660
    void Stop();                                                               // 0x840ac0
    std::vector<EntityCategory> TargetPriorities() const { return mTargetPriorities; } // 0x83f920
    bool CanAttack(Unit&) const;                                              // 0x840720
    bool CanReach(const gpg::Vector3&) const;                                 // 0x8407b0
    bool HasUnitState(int state) const;                                      // 0x8409e0
    bool Idle() const;                                                      // 0x840a40
    int Size() const { return int(mMembers.size()); }                          // 0x840710

    ESquadClass mClass=SQUADCLASS_Unassigned;                                 // +0x28
    std::string mFormationName;                                               // +0x2c
    Sim* mSim=nullptr;                                                       // +0x58
    std::vector<EntityCategory> mTargetPriorities;                             // +0x48
};

class CPlatoon : public CScriptObject {
public:
    CPlatoon();                                                               // 0x840e40
    CPlatoon(Sim&,SimArmy&,const char* pattern,const char* ai);               // 0x840fd0
    ~CPlatoon() override;                                                     // 0x841260
    CPlatoon(const CPlatoon&)=delete;
    CPlatoon& operator=(const CPlatoon&)=delete;
    static int InstanceCount();                                               // 0x8497c0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                    // 0x83f960
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x83f980
    static CPlatoon* FromWeakHead(WeakLink** p) {
        return static_cast<CPlatoon*>(CScriptObject::FromWeakHead(p));
    }
    static CPlatoon* FromRef(gpg::RRef);                                       // 0x650000
    static CPlatoon* Require(lua_State*,int,bool allowDestroyed=false);        // 0x64e7a0, 0x64e890
    void SetFlag12E(bool state) { mFlag12E=state; }                           // 0x83f9a0

    void Assign(const UnitSet&,ESquadClass);                                  // 0x842170
    void Assign(Unit&,ESquadClass);                                           // 0x8421d0
    void Remove(Unit&);                                                       // 0x8422a0
    void TransferTo(CPlatoon& pool);                                          // 0x842300
    void SetAI(const char*);                                                  // 0x841670
    int Count(const char* id) const;                                          // 0x8426c0
    int Count(const EntityCategory&) const;                                   // 0x842700
    bool HasUnitState(ESquadClass,int state) const;                            // 0x848f60
    void Select(const char* id,int limit,UnitSet& out) const;                  // 0x842790
    void Select(ESquadClass,const EntityCategory&,int limit,UnitSet& out) const; // 0x842740
    int CountUnitsNear(const EntityCategory&,const gpg::Vector3&,float radius) const; // 0x842580
    bool CanForm(const char* name,const gpg::Vector3&,float radius) const;    // 0x841770
    void FormInto(CPlatoon& dst,const char* name,const gpg::Vector3&,float radius); // 0x841b60
    void SetSkirmishBase(AiSkirmishBase*);                                    // 0x91e870
    void ReleaseInstance();                                                   // 0x91e8a0
    void OnDestroy();                                                         // 0x841630
    void SetTaskType(ESkirmishPlatoonTaskType);                               // 0x841700
    ESkirmishPlatoonTaskType TaskType() const;                                // 0x841710
    bool Idle() const;                                                      // 0x848fb0
    bool Contains(Unit&) const;                                               // 0x841720
    float MaxRange() const;                                                    // 0x842c00
    float MinRange() const;                                                    // 0x842c50
    std::int16_t Threat(EThreatType) const;                                    // 0x842cc0
    UnitSet GetFerryBeacons() const;                                          // 0x842a80
    UnitSet Units() const;                                                    // 0x842970
    std::string MovementLayer();                                              // 0x842e00
    void Reset104();                                                         // 0x842470
    CSquad& AddSquad(ESquadClass,const char* formation);                      // 0x8424a0
    ESquadClass SquadOf(Unit&) const;                                         // 0x842110
    Unit* FindTarget(ESquadClass,EAlliance,bool requireAttack,
                     const gpg::Vector3&,float radius) const;                  // 0x8432b0
    CSquad* GetSquad(ESquadClass) const;                                      // 0x842550

    Sim* mSim=nullptr;                                                       // +0x34
    gpg::fastvector_n<CSquad*,8> mSquads;                                     // +0x38, owned
    std::string mTemplateName,mAI,mUniqueName;                                // +0x68,+0x84,+0xa0
    std::string mTextBC,mTextD8;                                              // +0xbc,+0xd8
    int mValueF4=7;                                                          // +0xf4
    AiSkirmishItem* mItem=nullptr;                                            // +0xf8
    AiSkirmishBase* mSkirmishBase=nullptr;                                    // +0xfc
    std::unique_ptr<RootPlatoonTask> mController;                                   // +0x100
    int mValue104=0,mValue108=0;
    float mValue10C=0,mValue110=0;
    LuaObject mData;                                                         // +0x114
    SimArmy* mArmy=nullptr;                                                  // +0x128
    bool mFlag12C=false,mFlag12D=false,mFlag12E=false,mFlag12F=false;
    bool mFlag130=false,mFlag131=false,mFlag132=false;
    std::string mText134;
private:
    explicit CPlatoon(const LuaObject&);
};
} // namespace Moho
