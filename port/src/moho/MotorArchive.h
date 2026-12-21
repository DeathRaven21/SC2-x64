#pragma once
#include "EntityMotor.h"
#include "gpg/Archive.h"

namespace Moho {
void MOTOR_RegisterReflection();
void ReadMotor(gpg::ReadArchive&,std::unique_ptr<Motor>&,gpg::RRef* owner);
void WriteMotor(gpg::WriteArchive&,const std::unique_ptr<Motor>&,gpg::RRef* owner);
} // namespace Moho
