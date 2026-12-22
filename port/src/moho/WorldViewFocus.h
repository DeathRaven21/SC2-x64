#pragma once
#include "UserCommandMode.h"
#include <array>

namespace Moho {
struct WorldPointer;
namespace ui {
// The original PC HUD retains the intersection of ordinary command
// capabilities and eight additional button names between panel updates.
struct HudCommandState {
    unsigned common=unsigned(RULEUCC_Invalid);                                 // 0x18f3414
    std::array<std::string,8> buttons;                                          // 0x18f3418
};
inline HudCommandState hudCommands;
} // namespace ui

struct WorldViewFocus {
    bool active=false;                                                         // +0x8e1
    bool refresh=false;                                                        // +0x8e2
    UserCommandMode saved;                                                     // +0x8e4

    void Lose(lua_State*,WorldPointer&);                                       // 0xc28450
    void Gain(lua_State*,bool controller);                                     // 0xc285b0
    void Clear() { saved={}; }                                                 // 0xc28680
    bool AllowEndMode(lua_State*,bool request,bool controller);                // 0xbce340
};
} // namespace Moho
