#pragma once
#include "Broadcaster.h"
#include "TargetWaterSide.h"
#include "STICommand.h"
#include "CommandUnits.h"
#include "ScriptObject.h"
#include <vector>

namespace Moho {
class Unit;
class Sim;
class Entity;
enum ECommandEvent : int {};

struct SCommandTarget {
    SCommandTarget()=default;
    explicit SCommandTarget(Entity*);                                          // 0x6574d0
    explicit SCommandTarget(gpg::Vector3);                                     // 0x6a0b70
    SCommandTarget(const SSTITarget&,Sim&);                                    // 0x6a0ba0
    SCommandTarget(const SCommandTarget&)=default;
    bool operator==(const SCommandTarget&) const;                             // 0x692650
    SCommandTarget& operator=(const SCommandTarget&);                          // 0x6926e0
    SSTITarget Snapshot() const;                                               // 0x6a0d60
    void CheckMobile(const Sim&);                                              // 0x6a0df0
    void SelectTargetBone(TargetWaterSide);                                  // 0x6a0ef0, 0x6a0f50
    void SelectTargetBone();                                                  // 0x6a0e90
    bool IsValid() const;                                                     // 0x6a0fb0
    gpg::Vector3 Position(bool origin) const;                                 // 0x6a1030
    SOCellPos Cell() const;                                                   // 0x6a11c0
    gpg::Rect2i Bounds() const;                                               // 0x6a12d0
    Entity* Resolve() const;                                                  // 0x6a1400
    bool SameEntity(const SCommandTarget&) const;                             // 0x6a1460
    bool IsMobile() const;                                                    // 0x6a14c0
    bool LostOrDead() const;                                                  // 0x6a14e0
    bool IsAir() const;                                                       // 0x6a1510
    int mType=STITARGET_None;
    ScopedWeakPtr<Entity> mEntity;
    gpg::Vector3 mPosition{};
    int mBone=-1;
    bool mMobile=false;
};

class CUnitCommand : public CScriptObject, public Broadcaster<ECommandEvent> {
public:
    // Blank state created before loading the command and resolving references.
    CUnitCommand();                                                            // 0x7f2f00
    CUnitCommand(Sim*,const SUnitCommand&);                                    // 0x7f30e0
    ~CUnitCommand() override;                                                 // 0x7f3440
    void Link(CUnitCommand&);                                                 // 0x7f4700
    gpg::RType* GetClass() const override;                                     // 0x7f2ba0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x7f2bc0
    static void RegisterReflection();
    static int InstanceCount();                                                // 0x7f6240
    static CUnitCommand* FromWeakHead(WeakLink** head) {
        return static_cast<CUnitCommand*>(CScriptObject::FromWeakHead(head));
    }

    bool IsNonModuleFactoryBuild() const;                                      // 0x7f4210
    bool Flag14B() const { return mUnknown14B; }                               // 0x7f2be0
    bool Flag14C() const { return mUnknown14C; }                               // 0x7f2bf0
    auto LinkedCommands() const { return mLinked; }                            // 0x7f2c00
    auto InsertLinked(std::size_t index,std::size_t n,const ScopedWeakPtr<CUnitCommand>& value) {
        return InsertWeak(mLinked,index,n,value);
    }
    void AppendLinked(const ScopedWeakPtr<CUnitCommand>& value) {             // 0x7f5770
        InsertLinked(mLinked.size(),1,value);
    }
    void SetValue68(float v) { mVariable.mUnknown68=v; mDirty=true; }           // 0x7f2c20
    void SetValue6C(float v) { mVariable.mUnknown6C=v; mDirty=true; }           // 0x7f2c30
    void NotifyListeners() { Notify(ECommandEvent(0)); }                       // 0x7f4820
    bool PatrolOrAttack(bool allowAttack) const {                         // 0x7f41d0
        return mVariable.mType==UNITCOMMAND_Patrol || mVariable.mType==UNITCOMMAND_FormPatrol ||
               (allowAttack && mVariable.mType==UNITCOMMAND_Attack && mTarget.mType==2);
    }
    bool LinkedFlagsSet() const;                                               // 0x7f47a0

    Sim* mSim=nullptr;
    SSTICommandConstantData mConstant;
    SSTICommandVariableData mVariable;
    CommandUnits mUnits;
    bool mUnknown120=false,mUnknown121=false;
    SCommandTarget mTarget;
    unsigned mSequence=0;
    bool mUnknown148=false,mDirty=true,mUnknown14A=false;
    bool mUnknown14B=false,mUnknown14C=false;
    std::vector<ScopedWeakPtr<CUnitCommand>> mLinked;
    ScopedWeakPtr<Unit> mUnit;
    LuaObject mData;
};
} // namespace Moho
