#pragma once
#include "LuaBinder.h"
#include <cstdint>
#include <string>

namespace Moho {
std::int64_t UIMilliseconds(int hours,int minutes,int seconds,int millis);       // 0xa3a850

struct UIClock {
    // The view owns its current tick and interpolation fraction.
    const int* tick=nullptr;                                                   // +0x474
    const float* fraction=nullptr;                                             // +0x47c
    double (*seconds)()=nullptr;                                              // defaults to GameSeconds

    std::string GetGameTime() const;                                          // 0xa42420
    float GetGameTimeSeconds() const;                                         // 0xa424f0
    std::string GetSystemTime() const;                                        // 0xa42650
    float GetSystemTimeSeconds() const;                                       // 0xa427a0
    static std::string FormatTime(int wholeSeconds);                           // 0xa42870
    static const LuaBinding bindings[5];
    void Register(lua_State*);
};

struct UIClockBindings {
    UIClockBindings(LuaInitGroups&,UIClock&);
private:
    CScrLuaBinder mGame,mGameSeconds,mSystem,mSystemSeconds,mFormat;
};

} // namespace Moho
