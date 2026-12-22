#pragma once
#include <functional>
#include <memory>

struct GSMGameData;
struct GSMPlayerData;

namespace Moho {
struct GSMUpdateServices;
// Player profile fields read while preparing a lobby. These are separate
// ratings in the original profile. One option selects the second value.
struct GSMRatings {
    bool loaded=false;
    float primary=0;                                                          // profile +0x1388
    float alternate=0;                                                        // profile +0xb1c
};
float GetLobbyRating(const GSMGameData&,GSMRatings*);                          // 0xb02ef0

struct GSMHostServices {
    std::shared_ptr<GSMRatings> ratings;
    bool flag2E0=false;                                                       // 0x18f2340
    std::function<bool(const GSMGameData&,bool)> start;
    std::function<bool(const GSMPlayerData&,GSMGameData)> join;
    std::shared_ptr<const GSMUpdateServices> user;
    std::function<bool(const GSMGameData&,unsigned&,unsigned short&)> address;
};
} // namespace Moho
