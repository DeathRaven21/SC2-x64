#pragma once
#include "BuilderSites.h"
#include "CommandList.h"
#include "Task.h"
#include "ScopedWeakPtr.h"
#include <memory>

namespace Moho {
class CAiBuilderImpl;
class CBuilderArmManipulator;
class SimArmy;

class IAiBuilder {                                                            // 0x1364d1c
public:
    virtual ~IAiBuilder()=default;
    virtual bool IsEnabled() const=0;                                         // +0x04, 0x6582a0
    virtual void SetEnabled(bool)=0;                                          // +0x08, 0x658290
    virtual void InitialRally()=0;                                            // +0x0c, 0x657790
    virtual void Prune()=0;                                                   // +0x10, 0x657a80
    virtual bool Empty() const=0;                                             // +0x14, 0x657cd0
    virtual bool Dirty() const=0;                                             // +0x18, 0x657770
    virtual void SetDirty(bool)=0;                                            // +0x1c, 0x657780
    virtual CUnitCommandList& Commands()=0;                                   // +0x20, 0x657ce0
    virtual bool HasBuildCommand() const=0;                                   // +0x24, 0x657cf0
    virtual void Insert(CUnitCommand&,int index)=0;                           // +0x28, 0x657d40
    virtual bool Contains(const CUnitCommand*) const=0;                       // +0x2c, 0x657d60
    virtual int Size() const=0;                                               // +0x30, 0x657da0
    virtual CUnitCommand* At(int index) const=0;                              // +0x34, 0x657db0
    virtual void Remove(CUnitCommand&)=0;                                     // +0x38, 0x657de0
    virtual void ClearCommands()=0;                                           // +0x3c, 0x657e00
    virtual void SetBuildPosition(gpg::Vector3)=0;                            // +0x40, 0x657f70
    virtual gpg::Vector3 BuildPosition() const=0;                             // +0x44, 0x657fc0
    virtual void SetArmReady(bool)=0;                                         // +0x48, 0x657fe0
    virtual bool ArmReady() const=0;                                          // +0x4c, 0x657ff0
    virtual void SetSite(SOCellPos,const RUnitBlueprint*)=0;                  // +0x50, 0x658000
    virtual void RemoveSite(SOCellPos)=0;                                     // +0x54, 0x658030
    virtual void ClearSites()=0;                                              // +0x58, 0x658080
    virtual const RUnitBlueprint* NearestSite(SOCellPos&) const=0;            // +0x5c, 0x6580b0
    virtual void AddArm(const RUnitBlueprintBuildArmManipulator&)=0;          // +0x60, 0x659cc0
    virtual void SetArmsEnabled(bool)=0;                                      // +0x64, 0x659eb0
    virtual CBuilderArmManipulator* GetArm(unsigned) const=0;                  // +0x68, 0x659ee0
    virtual void EnableRepairTasks(bool)=0;                                   // +0x6c, 0x659f00
};

class LAiBuilderImpl : public CTask {                                         // 0x1364ec0
public:
    explicit LAiBuilderImpl(CAiBuilderImpl* owner=nullptr);                    // 0x6589e0
    ~LAiBuilderImpl() override;                                               // 0x658aa0
    int Execute() override;                                                   // 0x658a60
    static int InstanceCount();

    CAiBuilderImpl* mBuilder;
};

class CAcquireRepairTargetTask : public CTask {                               // 0x1364d90
public:
    CAcquireRepairTargetTask();                                               // 0x658f60
    CAcquireRepairTargetTask(CAiBuilderImpl*,Unit*);                          // 0x659050
    ~CAcquireRepairTargetTask() override;                                     // 0x659000
    int Execute() override;                                                   // 0x659390
    static int InstanceCount();

    Unit* mUnit;
    CAiBuilderImpl* mBuilder;
    bool mReclaiming=false;
};

// The army owns the driver thread. The builder owns its local task stage,
// repair tasks and arm manipulators. Its unit and its commands are borrowed.
class CAiBuilderImpl : public IAiBuilder {                                     // 0x1364dcc
public:
    CAiBuilderImpl()=default;                                                 // 0x6582b0
    explicit CAiBuilderImpl(Unit&);                                           // 0x6599a0
    CAiBuilderImpl(const CAiBuilderImpl&)=delete;
    CAiBuilderImpl& operator=(const CAiBuilderImpl&)=delete;
    ~CAiBuilderImpl() override;                                               // 0x659ad0

    bool IsEnabled() const override { return mEnabled; }
    void SetEnabled(bool v) override { mEnabled=v; }
    void InitialRally() override;
    void Prune() override;
    bool Empty() const override { return mCommands.empty(); }
    bool Dirty() const override { return mDirty; }
    void SetDirty(bool v) override { mDirty=v; }
    CUnitCommandList& Commands() override { return mCommands; }
    bool HasBuildCommand() const override;
    void Insert(CUnitCommand&,int index=-1) override;
    bool Contains(const CUnitCommand*) const override;
    int Size() const override { return int(mCommands.size()); }
    CUnitCommand* At(int index) const override;
    void Remove(CUnitCommand&) override;
    void ClearCommands() override;
    void SetBuildPosition(gpg::Vector3) override;
    gpg::Vector3 BuildPosition() const override;
    void SetArmReady(bool v) override { mArmReady=v; }
    bool ArmReady() const override { return mArmReady; }
    void SetSite(SOCellPos p,const RUnitBlueprint* bp) override { mSites.Set(p,bp); }
    void RemoveSite(SOCellPos p) override { mSites.Remove(p); }
    void ClearSites() override { mSites.Clear(); }
    const RUnitBlueprint* NearestSite(SOCellPos&) const override;
    void AddArm(const RUnitBlueprintBuildArmManipulator&) override;
    void SetArmsEnabled(bool) override;
    CBuilderArmManipulator* GetArm(unsigned) const override;
    void EnableRepairTasks(bool) override;

    Unit* mUnit=nullptr;                                                      // +0x04
    bool mEnabled=false,mArmReady=true,mDirty=true;
    gpg::Vector3 mBuildPosition{};
    BuilderSites mSites;                                                       // +0x18
    CTaskStage mStage;                                                         // +0x24
    std::vector<CAcquireRepairTargetTask*> mRepairTasks;                      // +0x38
    // The mesh can retire its actor and all attached arms before the
    // builder. Keep the indices stable while invalidating expired entries.
    std::vector<ScopedWeakPtr<CBuilderArmManipulator>> mArms;                 // +0x48
    ScopedWeakPtr<CTaskThread> mThread;                                       // +0x58
    CUnitCommandList mCommands;                                               // +0x60
};

std::unique_ptr<IAiBuilder> CreateAiBuilder(Unit&);                           // 0x659fc0
void TickAiStages(SimArmy&);                                                  // 0x65f5c0
} // namespace Moho
