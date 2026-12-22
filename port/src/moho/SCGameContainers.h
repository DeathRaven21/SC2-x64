#pragma once
#include "GSMPlayerData.h"
#include <list>
#include <map>

namespace Moho::gsm {
// Temporary containers in the PC map refresh and start-position check.
using MapPlayers=std::list<GSMPlayerData>;                                     // 0xc96080
using StartPlayers=std::map<unsigned char,unsigned>;                           // 0xc96130
} // namespace Moho::gsm
