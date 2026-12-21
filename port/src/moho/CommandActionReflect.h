#pragma once
#include "gpg/Archive.h"

namespace Moho {
class UnitWeapon;
gpg::ReadArchive& ReadUnitWeapon(gpg::ReadArchive&,UnitWeapon*&,gpg::RRef* owner); // 0x68fa00
gpg::WriteArchive& WriteUnitWeapon(gpg::WriteArchive&,UnitWeapon*,gpg::RRef* owner); // 0x68fa70
void COMMAND_RegisterActionTasks();
void COMMAND_RegisterCaptureAndReclaim();
void COMMAND_RegisterAbilityTask();
void COMMAND_RegisterCarrierTasks();
void COMMAND_RegisterFerryTasks();
} // namespace Moho
