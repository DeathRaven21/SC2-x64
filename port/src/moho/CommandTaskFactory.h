#pragma once
#include "CommandDispatchImpl.h"
#include <stdexcept>

namespace Moho {
class RUnitBlueprint;
class UnitWeapon;
struct NavigationGoal;

// The dispatcher owns no tasks. A child is owned by its parent's thread.
// A detached root is adopted by IAiCommandILDispatchImpl. Factories reached
// before their implementation is available fail with the original task name.
class CommandTaskFactory : public CommandTaskServices {
public:
    CCommandTask* CreateTask(CCommandTask*,Unit&,CUnitCommand&) override;       // 0x6d3f30
    void BecameIdle(Unit&) override;
    void CommandAdded(Unit&) override;
protected:
    friend class CUnitPatrolTask;
    friend class CUnitAssistMoveTask;
    friend class CUnitGuardTask;
    friend class CUnitEscortTask;
    friend class CUnitMobileBuildTask;
    friend class CUnitAbilityTask;
    friend class CUnitPodAssist;
    virtual CCommandTask* Jump(CCommandTask&,CUnitCommand&,gpg::Vector3);      // 0x6e6870
    virtual CCommandTask* AssistMove(CCommandTask&,const NavigationGoal&);     // 0x6bb700
    virtual CCommandTask* FactoryBuild(CCommandTask&,RUnitBlueprint&,CUnitCommand*,Unit*); // 0x6c5940
    virtual CCommandTask* MobileBuild(CCommandTask&,RUnitBlueprint&,const gpg::Vector3&,const Quaternionf&,const gpg::Vector3&); // 0x6c2d80
    virtual CCommandTask* Attack(CCommandTask&,const SCommandTarget&,UnitWeapon*); // 0x6bc2b0
    virtual CCommandTask* FormAttack(CCommandTask&,const SCommandTarget&);   // 0x6bc340
    virtual CCommandTask* Teleport(CCommandTask&,const SCommandTarget&,Unit&,const VTransform&,bool); // 0x6f9ff0
    virtual CCommandTask* Guard(CCommandTask&,const SCommandTarget&);          // 0x6e48f0
    virtual CCommandTask* Escort(CCommandTask&,const SCommandTarget&);         // 0x6dc4d0
    virtual CCommandTask* Patrol(CCommandTask&,const NavigationGoal&,bool); // 0x6ee510
    virtual CCommandTask* Ferry(CCommandTask&,const gpg::Vector3&) { // 0x6dead0
        throw std::logic_error("CUnitFerryTask unavailable");
    }
    virtual CCommandTask* FormPatrol(CCommandTask&,const NavigationGoal&); // 0x6ee580
    virtual CCommandTask* Reclaim(CCommandTask&,const SCommandTarget&);        // 0x6f1e50
    virtual CCommandTask* Capture(CCommandTask&,const SCommandTarget&);        // 0x6cf220
    virtual CCommandTask* Upgrade(CCommandTask&,RUnitBlueprint&);             // 0x6c35e0
    virtual CCommandTask* Script(CCommandTask&,const LuaObject&);              // 0x6f7c70
    virtual CCommandTask* Repair(CCommandTask&,Unit&);                        // 0x6c4a00
    virtual CCommandTask* Sacrifice(CCommandTask&,const SCommandTarget&) { // 0x6f6170
        throw std::logic_error("CUnitSacrificeCaptureTask unavailable");
    }
    virtual CCommandTask* PodAssist(CCommandTask&);                           // 0x6ef820
    virtual CCommandTask* PodDock(CCommandTask&);                             // 0x6f0870
    virtual CCommandTask* WaitForFerry(CCommandTask&,const NavigationGoal&,Unit*) { // 0x6df1a0
        throw std::logic_error("CUnitWaitForFerryTask unavailable");
    }
    virtual CCommandTask* CarrierRetrieve(CCommandTask&,const CommandUnits&);   // 0x6d1180
    virtual CCommandTask* CarrierLand(CCommandTask&,Unit&);                    // 0x6d1b30
    virtual CCommandTask* Refuel(CCommandTask&,Unit&);                         // 0x6f56f0
    virtual CCommandTask* CallTeleport(CCommandTask&,Unit&);                   // 0x6cbb10
    virtual CCommandTask* CallTransport(CCommandTask&,Unit&); // 0x6ca5e0
    virtual CCommandTask* CallLandTransport(CCommandTask&,Unit&);              // 0x6cafd0
    virtual CCommandTask* CallAirStaging(CCommandTask&,Unit&);                 // 0x6cc710
    virtual CCommandTask* LoadUnits(CCommandTask&,const CommandUnits&);        // 0x6fb660
    virtual CCommandTask* CarrierLaunch(CCommandTask&,const NavigationGoal&,const CommandUnits&); // 0x6d2500
    virtual CCommandTask* UnloadUnits(CCommandTask&,const NavigationGoal&,
                                      const CommandUnits&,CUnitCommand*);      // 0x6fca20
    virtual CCommandTask* Ability(CCommandTask*,Unit&,Sim&,CUnitCommand&); // 0x6b2ea0
    virtual CCommandTask* GroupSync(CCommandTask*,Unit&,Sim&,const gpg::Vector3&); // 0x6e0530
    virtual CCommandTask* GuardFerry(CCommandTask&,Unit*) {                   // 0x6deb30
        throw std::logic_error("CUnitFerryTask unavailable");
    }
private:
    CCommandTask* Dispatch(CCommandTask*,Unit&,CUnitCommand&);
    CCommandTask* Transport(CCommandTask&,Unit&,CUnitCommand&);
    CCommandTask* LoadInto(CCommandTask&,Unit& carrier,bool reverse);
};

CCommandTask* DetachFromTransportCommand(CCommandTask&);                       // 0x6fce70
} // namespace Moho
