#pragma once
#include "GSMGameData.h"

namespace gpg { class Stream; }

namespace Moho {
// Lobby packets use their own field and player ordering, distinct from saves.
// The connection mode at adapter+0x10 selects the two 64-bit IDs.
bool WriteGSMGameData(gpg::Stream&,const GSMGameData&,unsigned mode);                      // 0xaecd50
bool ReadGSMGameData(gpg::Stream&,GSMGameData&,unsigned mode);                             // 0xaed770
} // namespace Moho
