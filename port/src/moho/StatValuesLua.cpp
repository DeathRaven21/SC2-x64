#include "StatValues.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {

// Run both the lookup and the call inside lua_pcall. Either lookup can
// involve a script-defined __index metamethod.
int AppendChild(lua_State* state) {
    lua_getglobal(state,"table");
    lua_getfield(state,-1,"insert");
    lua_pushvalue(state,1);
    lua_pushvalue(state,2);
    lua_call(state,2,0);
    return 0;
}

class LuaStatSink final : public StatTableSink {
    lua_State* state_;
public:
    bool ok = true;
    explicit LuaStatSink(lua_State* state) : state_(state) {}
    void NewTable() override {
        if (!ok) return;
        if (!lua_checkstack(state_,6)) {
            ok=false;
            return;
        }
        lua_newtable(state_);
    }
    void Set(const char* key,int value) override {
        if (!ok) return;
        lua_pushinteger(state_,value);
        lua_setfield(state_,-2,key);
    }
    void Set(const char* key,float value) override {
        if (!ok) return;
        lua_pushnumber(state_,value);
        lua_setfield(state_,-2,key);
    }
    void Set(const char* key,const char* value) override {
        if (!ok) return;
        lua_pushstring(state_,value);
        lua_setfield(state_,-2,key);
    }
    void Append() override {
        if (!ok) return;
        // 0xecbf10 calls the global table.insert function. Keep the same
        // lookup for scripts that override it and contain callback errors
        // while WriteStatTable holds recursive mutexes.
        lua_pushcfunction(state_,AppendChild);
        lua_pushvalue(state_,-3);
        lua_pushvalue(state_,-3);
        ok=lua_pcall(state_,2,0,0)==0;
        lua_pop(state_,1);
    }
    void SetTable(const char* key) override {
        if (ok) lua_setfield(state_,-2,key);
    }
};

} // namespace

bool PushStatTable(lua_State* state,const StatItem& item) {
    const int top=lua_gettop(state);
    LuaStatSink sink(state);
    WriteStatTable(item,sink);
    if (!sink.ok) lua_settop(state,top);
    return sink.ok;
}

} // namespace Moho
