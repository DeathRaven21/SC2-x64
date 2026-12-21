#pragma once
#include "ScriptObject.h"

namespace Moho {

// The task event is the primary base. The Lua holder stores the address
// of the CScriptObject subobject, at +0x10 in the original.
class CScriptEvent : public CTaskEvent, public CScriptObject {                   // 0x1348a60, 0x1348a68
public:
    CScriptEvent();                                                             // 0x4fd5e0
    ~CScriptEvent() override;                                                   // 0x4fd680
    gpg::RType* GetClass() const override;                                      // 0x4fd5a0
    gpg::RRef GetDerivedObjectRef() override;                                   // 0x4fd5c0

    static int InstanceCount();                                                // 0x4ff250
    static void RegisterReflection();
    static CScriptEvent* Find(const LuaObject& value);                           // 0x4ff940
    // Called by Lua bindings. Raises a Lua argument error on failure.
    static CScriptEvent* Require(lua_State*,int index);                         // 0x4ffa50
};

class CWaitForTask : public CTask {                                             // 0x1348b28
public:
    CWaitForTask();                                                             // 0x4fe5a0
    explicit CWaitForTask(const LuaObject&);                                    // 0x4fe650
    ~CWaitForTask() override;                                                   // 0x4fe700
    int Execute() override;                                                     // 0x4fe7e0
    static int InstanceCount();                                                // 0x4ff410

    WeakPtr<STaskEventLinkage> mLink;                                           // x86 +0x1c
    LuaObject mEvent;                                                           // x86 +0x24
};

} // namespace Moho
