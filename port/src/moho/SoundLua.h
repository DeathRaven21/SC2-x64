#pragma once
#include "LuaBinder.h"
#include <array>
#include <optional>

namespace Moho {

void RegisterSoundHandleType();                                               // 0x1066b30

// The sound constructor and localized bank selector are core functions.
// The remaining commands and the reflected handle class belong to User.
class SoundLuaBindings {
public:
    explicit SoundLuaBindings(LuaInitGroups&);
    static const std::array<LuaBinding,30> entries;
private:
    CScrLuaClassBinder mClass;
    std::array<std::optional<CScrLuaBinder>,30> mFunctions;
};

} // namespace Moho
