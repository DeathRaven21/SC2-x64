#pragma once
#include "gpg/Geometry.h"
#include "ScriptObject.h"
#include <memory>
#include <stdexcept>
#include <string>

namespace Moho {
class AiSkirmishResourceManager;
class CAiBrain;
struct EntityCategory;
class LuaMetatableFactory;
LuaMetatableFactory& SkirmishBaseMethods();                                   // 0x1577e04
class Unit;
class RAiSkirmishEngineerBlueprint;
class RAiSkirmishItemBlueprint;
struct AiSkirmishBaseState;

// The skirmish planner owns this callback, borrowed by each of its units.
class AiSkirmishBase : public CScriptObject {
public:
    AiSkirmishBase();                                                         // 0x91d580
    AiSkirmishBase(CAiBrain&,const std::string&,gpg::Vector3,float radius);     // 0x91d120
    AiSkirmishBase(const AiSkirmishBase&)=delete;
    AiSkirmishBase& operator=(const AiSkirmishBase&)=delete;
    ~AiSkirmishBase() override=default;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<AiSkirmishBase>(); } // 0x91d0a0
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }       // 0x91d0c0
    virtual void UnitIdle(Unit&);                                              // 0x91f130

    virtual void UnitCompleted(Unit&);                                        // 0x91de10
    virtual void UnitDestroyed(Unit&);                                        // 0x91e380
    gpg::Vector3 FindBuildPosition(Unit&,const RAiSkirmishEngineerBlueprint&,gpg::Vector3); // 0x91e9a0
    bool CanPlace(Unit&,const RAiSkirmishEngineerBlueprint&);                   // 0x91f0c0
    unsigned CachePositions(int jumps,int step);                              // 0x91e8c0
    void AddItem(RAiSkirmishItemBlueprint&);                                  // 0x91f500
    void ApplyTemplate(const char* name,bool startup);                          // 0x91f660
    void ScanMassPoints();                                                    // 0x91d770
    void RefreshMassPoints();                                                 // 0x91dbe0
    bool HasFreeMassPoint() const;                                            // 0x91db30
    bool MeetsMassTarget() const;                                             // 0x91db60
    void Assign(Unit&);                                                       // 0x91f240
    void CheckFactories();                                                    // 0x91f280
    void UndoItemStart(Unit&);                                                 // 0x91f1f0
    void AddEngineer(Unit&);                                                  // 0x91f3c0
    void AddFactory(Unit&);                                                   // 0x91f3f0
    void RemoveEngineer(Unit&);                                                // 0x91f420
    void SetEngineerLimit(int);                                               // 0x91f460
    void RemoveFactory(Unit&);                                                 // 0x91f470
    int CountFactories(const EntityCategory&) const;                            // 0x91f480,0x94ef50
    int Count(Unit&) const;                                                   // 0x91f290
    int Count(const std::string&) const;                                      // 0x91f330

    AiSkirmishResourceManager* mResources=nullptr;                             // +0x44
    float mIncomeWeight=0;                                                     // +0x6c
    gpg::Vector3 mPosition{};                                                  // +0xa0
    std::shared_ptr<AiSkirmishBaseState> mState;
};
} // namespace Moho
