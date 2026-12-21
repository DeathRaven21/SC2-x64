#pragma once
extern "C" {
#include <lua.h>
}

namespace Moho {
// Simulation callbacks are protected and typically discard the error on
// return. A host can inspect it while it is still on the stack. The observer
// borrows both strings only for the duration of the notification.
class LuaCallObserver {
public:
    LuaCallObserver() : mPrevious(sCurrent) { sCurrent=this; }
    LuaCallObserver(const LuaCallObserver&)=delete;
    LuaCallObserver& operator=(const LuaCallObserver&)=delete;
    virtual ~LuaCallObserver() { sCurrent=mPrevious; }
    virtual void OnError(const char* method,const char* message) noexcept=0;
    static void Report(lua_State* L,const char* method) noexcept {
        if (!sCurrent) return;
        const char* text=lua_type(L,-1)==LUA_TSTRING ? lua_tostring(L,-1) : "(non-string error)";
        sCurrent->OnError(method,text);
    }
private:
    inline static thread_local LuaCallObserver* sCurrent=nullptr;
    LuaCallObserver* mPrevious;
};

inline int LuaCallback(lua_State* L,int arguments,int results,const char* method) {
    int status=lua_pcall(L,arguments,results,0);
    if (status) LuaCallObserver::Report(L,method);
    return status;
}
} // namespace Moho
