#pragma once
#include "../src/moho/SteamMapPacks.h"

namespace stocksteam {
// Return only a tagged two-bit result. Crashes, a failed startup and an
// unrecognized executable must never be interpreted as installed packs.
enum Result : int {
    BadLibrary=11, NoSteam=12, WrongGame=13, Success=0x53433240
};
inline int Encode(const Moho::SteamMapPacks& packs) {
    return Success | (packs.Contains(4)?1:0) | (packs.Contains(5)?2:0);
}
inline bool Decode(std::uint32_t code,Moho::SteamMapPacks& packs) {
    packs={};
    if ((code&~3u)!=Success) return false;
    packs=Moho::SteamMapPacks::Query([code](std::uint32_t id) {
        return (code&(id==40136?2u:1u))!=0;
    });
    return true;
}
} // namespace stocksteam
