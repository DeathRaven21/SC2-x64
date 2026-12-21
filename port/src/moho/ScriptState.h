#pragma once
#include <string_view>

struct lua_State;

namespace Moho {

// LuaPlus state used by data scripts. Owners of LuaObject references must
// release them before this state is destroyed.
class ScriptState {
public:
    ScriptState();                                                             // 0x46fa80
    ~ScriptState();                                                            // 0x46f760
    ScriptState(const ScriptState&)=delete;
    ScriptState& operator=(const ScriptState&)=delete;
    lua_State* Get() const { return mState; }

    // Run in globals. Returns 0 on success or leaves a Lua error on top.
    int Run(std::string_view bytes,const char* path);
private:
    lua_State* mState;
};

} // namespace Moho
