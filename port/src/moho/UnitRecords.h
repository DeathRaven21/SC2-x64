#pragma once
#include "ScopedWeakPtr.h"
#include "gpg/Geometry.h"

namespace gpg { class ReadArchive; class WriteArchive; }
namespace Moho {
class IFormationInstance;
class IUnit;
class Unit;

// Parts of the +0x88c cache not already represented in Unit and UnitGuardState.
struct UnitCacheFields {
    IFormationInstance* mFormation=nullptr;                                   // +0x88c, borrowed
    unsigned mUnknown898=0;
    bool mUnknown89C=false;
    float mUnknown8A4=0;
    gpg::Vector3 mUnknown8A8{};
};
struct SInfoCache : UnitCacheFields {
    ScopedWeakPtr<IUnit> mUnit;                                               // +0x890
    float mGoalMargin=0;                                                     // +0x8a0
};

void UNIT_RegisterRecords();
void UNIT_TransferCache(gpg::ReadArchive&,Unit&);
void UNIT_TransferCache(gpg::WriteArchive&,Unit&);
void UNIT_TransferTrackedDamage(gpg::ReadArchive&,Unit&);
void UNIT_TransferTrackedDamage(gpg::WriteArchive&,Unit&);
} // namespace Moho
