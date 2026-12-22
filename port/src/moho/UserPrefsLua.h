#pragma once
#include "LuaBinder.h"
#include "UserPrefs.h"
#include <array>
#include <optional>

namespace Moho {
// The session owns both the preference data VM and these UI bindings.
// Device capabilities come from the selected adapter, in enumeration order.
class UserPrefsLua {
public:
    struct SampleMode { unsigned type,quality; };
    explicit UserPrefsLua(CUserPrefs& store) : preferences(store) {}
    CUserPrefs& preferences;
    std::vector<SampleMode> modes;
    static const LuaBinding bindings[7];
    void Register(lua_State*);
};

class UserPreferenceBindings {
public:
    UserPreferenceBindings(LuaInitGroups&,UserPrefsLua&);
private:
    std::array<std::optional<CScrLuaBinder>,7> forms;
};
} // namespace Moho
