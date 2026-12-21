#pragma once
#include "ScriptEvent.h"

namespace Moho {

bool LuaIsMainThread(lua_State* state);                                          // 0x500a60

// The Lua task owns its coroutine handle. Keep the main state and the
// borrowed stage alive until every task and script callback has finished.
class CLuaTask : public CTask {                                                  // 0x1348aac
public:
    CLuaTask(CTaskThread* thread,lua_State* child);                              // 0x4fd710
    ~CLuaTask() override;                                                       // 0x4fd7b0
    void AppendArgument(const LuaObject&);                                      // 0x4fd850
    int Execute() override;                                                     // 0x4fd8c0
    lua_State* State() const { return mState; }
    int ArgumentCount() const { return mArguments; }
    static CLuaTask* Find(lua_State*);
    static int InstanceCount();                                                // 0x4ff320

    static void RegisterReflection();
    static const LuaBinding Bindings[6];
    static void Register(lua_State*,CTaskStage&);

private:
    friend struct CLuaTaskSerializer;
    CLuaTask();                                                                 // 0x4fd9d0
    void Bind(lua_State*);
    lua_State* mState=nullptr;                                                  // x86 +0x1c
    int mArguments=0;                                                          // x86 +0x20
    bool* mRemoved=nullptr;                                                     // x86 +0x24
    LuaObject mHandle;
};

} // namespace Moho
