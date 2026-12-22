#pragma once
#include "LuaBinder.h"
#include "UserPrefs.h"
#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <ostream>

namespace Moho {
// The user VM shares one dump stream. The embedding application decides
// where requests can create a file. A detached host never opens a path.
class UserDumpLua {
public:
    explicit UserDumpLua(CUserPrefs& data) : prefs(data) {}
    using OpenStream=std::function<std::unique_ptr<std::ostream>(const char*)>;
    OpenStream open;
    CUserPrefs& prefs;
    void Open(const char* name);
    void Write(const char* data);
    bool Close();
    bool Active() const { return bool(stream); }
    static const LuaBinding bindings[4];
    void Register(lua_State*);
private:
    std::unique_ptr<std::ostream> stream;
};

class UserDumpBindings {
public:
    UserDumpBindings(LuaInitGroups&,UserDumpLua&);
private:
    std::array<std::optional<CScrLuaBinder>,4> forms;
};
} // namespace Moho
