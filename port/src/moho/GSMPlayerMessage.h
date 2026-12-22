#pragma once
#include "GSMPlayerData.h"

namespace gpg { class Stream; }

namespace Moho {
// The session packets and the save archive use different field sets.
bool WriteGSMPlayerData(gpg::Stream&,const GSMPlayerData&);                   // 0xae56c0
bool ReadGSMPlayerData(gpg::Stream&,GSMPlayerData&);                          // 0xae5b50
} // namespace Moho
