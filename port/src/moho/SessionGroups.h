#pragma once
#include "SessionSave.h"
#include "UserCommand.h"

namespace Moho {
std::shared_ptr<SSessionSaveData> CaptureSessionGroups(const UserEntityMap&);     // 0xa8d2f0
void RestoreSessionGroups(UserOrderContext&,std::shared_ptr<SSessionSaveData>&);
} // namespace Moho
