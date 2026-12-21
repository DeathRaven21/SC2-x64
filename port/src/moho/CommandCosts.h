#pragma once
#include "Economy.h"
#include <map>
#include <stdexcept>
#include <string>

namespace Moho {
class Unit;
class CUnitCommand;
class CUnitCommandQueue;
class RWeaponBlueprint;
class UnitWeapon;

// IAiSiloBuild slots used by command admission. WeaponBlueprint combines
// the +0x2c lookup and the returned weapon's +0x48 blueprint field.
class IAiSiloBuild {
public:
    virtual ~IAiSiloBuild()=default;
    virtual int Ammo(int slot)=0;                                            // +0x14
    virtual bool Full(int slot)=0;                                            // 0x68da60
    virtual const RWeaponBlueprint* WeaponBlueprint(int slot)=0;                // 0x68dbf0
    virtual bool Build(int) {                                                 // +0x20
        throw std::logic_error("silo construction unavailable");
    }
    virtual void RefreshWeapons() {                                           // +0x04, 0x68d960
        throw std::logic_error("silo weapon refresh unavailable");
    }
    virtual void Tick() {                                                    // +0x24
        throw std::logic_error("silo tick unavailable");
    }
    virtual bool IsBuilding(int) const {                                      // +0x08
        throw std::logic_error("silo build status unavailable");
    }
    virtual UnitWeapon* Weapon(int) const {                                   // +0x2c
        throw std::logic_error("silo weapon unavailable");
    }
    virtual int Queued(int) const {                                           // +0x10
        throw std::logic_error("silo queue size unavailable");
    }
    virtual int Capacity(int) const {                                         // +0x18
        throw std::logic_error("silo capacity unavailable");
    }
};

// The +0xd4 brain object receives the requested cost after CEconomy::Take,
// including orders for which the actual debit was capped at available funds.
class ICommandSpending {
public:
    virtual ~ICommandSpending()=default;
    void AddInstance(const std::string&);                                      // 0x961ad0
    void RemoveInstance(const std::string&);                                   // 0x961b50
    std::map<std::string,int> mSharedInstances;                                // +0xe0
    virtual void Record(Unit&,const SEconValue&)=0;                             // 0x965fc0
    virtual void RecordResearch(const std::string&) {                           // 0x967610, host boundary
        throw std::logic_error("research AI accounting unavailable");
    }
    virtual void RecordIncome(const SEconValue&) {                            // 0x965e90, host boundary
        throw std::logic_error("income AI accounting unavailable");
    }
};

bool CanAffordCommand(Unit*,CUnitCommand*,int count);                          // 0x7f4a00
void PayForCommand(Unit&,CUnitCommand&,int count);                             // 0x7f4c10
bool PayForBuildQueue(CUnitCommandQueue&,Unit&);                              // 0x7fb880
void RefundCommand(Unit*,CUnitCommand*);                                      // 0x7f4e40
} // namespace Moho
