#pragma once
#include "WeakObject.h"

namespace Moho {
class Unit;
class UserUnit;
class NavigationAgent;
class StatItem;

// The IUnit subobject carries an independent weak chain. Complete unit
// objects may have other base classes ahead of this interface.
class IUnit : public WeakObject {
public:
    IUnit()=default;                                                           // 0x795830
    virtual ~IUnit()=default;                                                  // 0x795840
    // The two concrete classes implement different sides of the original
    // cast table. Use native RTTI for the adjusted or null result.
    Unit* AsUnit();                                                          // +0x04, 0x7945c0
    const Unit* AsUnit() const;                                              // +0x00, 0x7945d0
    UserUnit* AsUserUnit();                                                   // +0x0c, 0x7945e0
    const UserUnit* AsUserUnit() const;                                      // +0x08, 0x7945f0
    NavigationAgent* GetNavigationAgent() const;                             // +0x10, 0x794600
    bool IsNavigatorIdle() const;                                            // +0x3c, 0x79a7b0

    StatItem* FindStat(const char* path) const;                              // +0x58, 0x7949d0
    StatItem* GetStat(const char* path) const;                               // +0x54, 0x7949f0
    StatItem* GetFloatStat(const char* path) const;                          // +0x50, 0x794a10
    StatItem* GetStringStat(const char* path) const;                         // +0x4c, 0x794a30
    static IUnit* FromWeakHead(WeakLink** head) {
        return head ? static_cast<IUnit*>(reinterpret_cast<WeakObject*>(head)) : nullptr;
    }
};

void IUNIT_RegisterReflection();

} // namespace Moho
