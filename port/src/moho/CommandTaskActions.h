#pragma once
#include "gpg/Geometry.h"
#include "gpg/Rect.h"
#include <stdexcept>
#include <string>
#include <vector>

namespace Moho {
class Unit;
class Entity;
class CCommandTask;
class CUnitCommand;
struct CommandUnits;
struct NavigationGoal;
struct UnitVendor;
class UnitWeapon;
class CAnimTree;
class Sim;
struct SCommandTarget;

// The command owner outlives its command tasks. Simulation hosts may
// override individual actions, including the default weapon dispatch.
class CommandTaskActions {
public:
    virtual ~CommandTaskActions()=default;
    virtual void AdjustDestination(Unit&,gpg::Vector3&,gpg::Rect2f&,
                                   bool fullMap,bool unitStep);               // 0x701f40
    virtual void SetWeaponTarget(UnitWeapon&,const SCommandTarget&) noexcept;   // 0x7df390
    virtual void FireWeapon(UnitWeapon&);                                      // 0x7df600
    virtual void MoveTo(CCommandTask&,const NavigationGoal&,CUnitCommand*,bool); // 0x6eb0f0
    virtual void CallTransport(CCommandTask&,Unit&);                          // 0x6ca5e0
    virtual void Kill(Unit&,Entity*,const char*,float);                        // 0x79aa90
    virtual void Resurrect(Unit&,Entity*,const char*,float);                   // 0x79b380
    virtual bool ShowVendor(UnitVendor&,CommandUnits&) {                       // 0x7da840
        throw std::logic_error("vendor interface unavailable");
    }
    virtual bool VendCostumes(UnitVendor&,CommandUnits&,const std::vector<std::string>&) {
        throw std::logic_error("costume purchase unavailable");              // 0x7da920
    }
    virtual bool VendWeapons(UnitVendor&,CommandUnits&,const std::vector<std::string>&) {
        throw std::logic_error("weapon purchase unavailable");               // 0x7daf40
    }
    virtual void RefreshCostume(Unit&);                                        // 0x7a1580
    virtual bool CostumeAnimation(CAnimTree&,const char*,int,const char*,int); // 0x71e470
};
CommandTaskActions& RequireCommandActions(Sim*);
} // namespace Moho
