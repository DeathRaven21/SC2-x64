#pragma once
#include "LuaBinder.h"
#include "ScriptObject.h"
#include <memory>

namespace Moho {

class CPathDebugger final : public CScriptObject {                            // 0x1394434
public:
    explicit CPathDebugger(const LuaObject&);                                 // 0x9cd900
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    static void RegisterReflection();
};

// Keep the owner alive while the user state accepts debugger calls. A normal
// Destroy releases the object immediately. Shutdown also releases open panels
// before the Lua state that owns their tables goes away.
class PathDebuggerLuaBindings {
public:
    explicit PathDebuggerLuaBindings(LuaInitGroups&);
private:
    static int Create(lua_State*);
    static int Destroy(lua_State*);
    CScrLuaClassBinder mClass;
    CScrLuaBinder mDestroy,mCreate;
    std::vector<std::unique_ptr<CPathDebugger>> mObjects;
};
} // namespace Moho
