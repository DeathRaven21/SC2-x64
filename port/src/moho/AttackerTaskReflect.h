#pragma once
#include "gpg/Archive.h"
#include "gpg/RPointerType.h"

namespace Moho {
class CAiAttackerImpl;
class CAcquireTargetTask;
class UnitWeapon;
void ATTACKER_RegisterTasks();
CAiAttackerImpl* ReadConcreteAttacker(gpg::ReadArchive&,gpg::RRef*);
void WriteConcreteAttacker(gpg::WriteArchive&,CAiAttackerImpl*,gpg::RRef*);
gpg::ReadArchive& ReadOwnedAcquisition(gpg::ReadArchive&,CAcquireTargetTask*&,gpg::RRef*);
gpg::WriteArchive& WriteOwnedAcquisition(gpg::WriteArchive&,CAcquireTargetTask*,gpg::RRef*);
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::UnitWeapon>
    =".PAVUnitWeapon@Moho@@";
template<> inline constexpr const char* PointerDescriptor<Moho::CAcquireTargetTask>
    =".PAVCAcquireTargetTask@Moho@@";
} // namespace gpg
