#pragma once
#include "ScriptState.h"
#include "LuaObject.h"
#include <cstdint>
#include <memory>
#include <string>

namespace Moho {

// A separate data VM owns the cached /lua/common/gameColors.lua environment.
// All caller indices are zero based, including the faction.
class GameColors {
public:
    const LuaObject& Environment();                                             // 0x539a60
    std::uint32_t Primary(int player,int faction);                              // 0x539b50
    std::uint32_t Secondary(int player,int faction);                            // 0x539fd0
    std::uint32_t Icon(int player,int faction);                                 // 0x53a450
    std::string PlayerString(int player);                                       // 0x53a8d0
    int PlayerCount();                                                          // 0x53aa40
    std::uint32_t Civilian();                                                   // 0x53ab30
    std::uint32_t Unidentified();                                               // 0x53ac50
    int ArmyIndex(std::uint32_t color);                                         // 0x53ad70
private:
    LuaObject Palette();
    std::uint32_t Select(int player,int faction,const char* field,const char* fallback);
    std::unique_ptr<ScriptState> mState;
    LuaObject mEnvironment;
};
GameColors& GetGameColors();

} // namespace Moho
